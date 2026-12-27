#!/usr/bin/env bash
# Jobs for long commands: start one detached, wait for it with a deadline, never a hand-written wait loop (plan
# wait-job-tool, docs/stuck-processes.md).
#
#   tools/job.sh start NAME -- CMD...     run CMD detached in the current directory; says how long its kind takes
#   tools/job.sh wait NAME [SECONDS] [--tail N]
#                                         wait for it, at most SECONDS (default 100, at most 3600); exits with the job's
#                                         code, 124 when still running, 125 when it died without an exit code. Up to
#                                         100 it is a foreground wait, over 100 one for run_in_background
#   tools/job.sh status [NAME]            every job: state, age, log lines, directory
#   tools/job.sh log NAME [N]             the last N lines of its log (default 40)
#   tools/job.sh stop NAME                kill the job (its whole process group); it writes its exit code
#   tools/job.sh reap [--kill]            stray wait loops, processes in removed worktrees, jobs in removed folders,
#                                         orphaned Xvfb servers (parent not xvfb-run)
#   tools/job.sh clean                    drop finished jobs older than a day
#
# A job lives in tmp/jobs/NAME/ of the main folder (worktrees too, found with git rev-parse --git-common-dir): log,
# pid, cwd, cmd, start and exit (written on success, failure and a kill), and kind for a command whose time is kept
# (set_kind): tmp/jobs/times holds the last 20 successful runs of each kind (plan wait-in-background). The first
# foreground wait on a job that usually has over 100 s left exits 124 at once; the next one waits. JOB_DIR overrides
# the folder (tests);
# REAP_AGE (seconds, default 900) the age of a loop reap lists, REAP_ONLY a text the processes reap looks at must hold.
set -u

die() {
	echo "job.sh: $*" >&2
	exit 2
}

jobs_dir() {
	if [ -n "${JOB_DIR:-}" ]; then
		echo "$JOB_DIR"
		return
	fi
	local common
	common=$(git rev-parse --git-common-dir 2>/dev/null) || die "not in a git folder (or set JOB_DIR)"
	echo "$(dirname "$(realpath "$common")")/tmp/jobs"
}

JOBS=$(jobs_dir)

# "1m05s" from seconds, in $age. This and set_state start no process: status and reap call them for every kept job.
set_age() {
	local s=$1
	if [ "$s" -ge 3600 ]; then
		printf -v age '%dh%02dm' $((s / 3600)) $((s % 3600 / 60))
	elif [ "$s" -ge 60 ]; then
		printf -v age '%dm%02ds' $((s / 60)) $((s % 60))
	else
		age=${s}s
	fi
}
human() {
	local age
	set_age "$1"
	echo "$age"
}

# The first line of file $1 in $line, empty when it is not there.
set_line() {
	line=''
	{ read -r line <"$1"; } 2>/dev/null
	return 0
}

job_dir() {
	[[ $1 =~ ^[A-Za-z0-9._-]+$ ]] || die "bad job name '$1' (letters, digits, . _ -)"
	echo "$JOBS/$1"
}

# running, done, died or none, in $state.
set_state() {
	local d=$1 line
	if [ -f "$d/exit" ]; then
		state='done'
		return
	elif [ ! -f "$d/pid" ]; then
		state=none
		return
	fi
	set_line "$d/pid"
	if [ -n "$line" ] && kill -0 "$line" 2>/dev/null; then
		state=running
	elif [ -f "$d/exit" ]; then # it ended between the two tests
		state='done'
	else
		state=died
	fi
}
state() {
	local state
	set_state "$1"
	echo "$state"
}

age_of() {
	local d=$1 t0 t1
	t0=$(cat "$d/start" 2>/dev/null || stat -c %Y "$d")
	if [ -f "$d/exit" ]; then t1=$(stat -c %Y "$d/exit"); else t1=$(date +%s); fi
	human $((t1 - t0))
}

log_lines() {
	if [ -f "$1/log" ]; then wc -l <"$1/log"; else echo 0; fi
}

last_line() {
	[ -f "$1/log" ] && tail -n 1 "$1/log" | cut -c1-160
}

# The kind of command "$@", in $kind: what its time is kept under. Empty for one that is not kept.
set_kind() {
	local -a w=("$@")
	local a prev=''
	kind=''
	while [ ${#w[@]} -gt 0 ]; do
		case ${w[0]} in
		env | nice | time | nohup | *=*) w=("${w[@]:1}") ;;
		bash | sh)
			if [ "${w[1]:-}" = -c ]; then
				read -r -d '' -a w <<<"${w[2]:-}"
			else
				w=("${w[@]:1}")
			fi
			;;
		*) break ;;
		esac
	done
	[ ${#w[@]} -gt 0 ] || return 0
	case ${w[0]##*/} in
	make)
		for a in "${w[@]:1}"; do [ "$a" = check ] && kind='make check'; done
		;;
	lane.sh) [[ ${w[1]:-} =~ ^(finish|push)$ ]] && kind="lane.sh ${w[1]}" ;;
	commit.sh | push_check.sh | release_scenarios.sh) kind=${w[0]##*/} ;;
	blender | render.sh)
		for a in "${w[@]}"; do
			[ "$prev" = --python ] && kind="blender ${a##*/}"
			prev=$a
		done
		;;
	esac
	return 0
}

# The median and the longest of the kept times of kind $1, in $usual and $longest; false without any.
set_usual() {
	local -a t
	[ -f "$JOBS/times" ] || return 1
	mapfile -t t < <(awk -F'\t' -v k="$1" '$1 == k {print $2}' "$JOBS/times" | sort -n)
	[ ${#t[@]} -gt 0 ] || return 1
	usual=${t[${#t[@]} / 2]}
	longest=${t[-1]}
}

# "40 s" or "4 min".
rough() {
	if [ "$1" -lt 100 ]; then echo "$1 s"; else echo "$((($1 + 30) / 60)) min"; fi
}

# The job's wrapper: runs CMD in its own process group and always writes its exit code. $1: the job folder.
# shellcheck disable=SC2016 # expanded by the wrapper's bash
WRAPPER='
d=$1
shift
echo $$ >"$d/pid"
child=
# The time of a successful run, when its kind is kept: the last 20 of each kind.
record() {
	local jobs=${d%/*} kind start
	[ -f "$d/kind" ] || return 0
	read -r kind <"$d/kind"
	read -r start <"$d/start"
	(
		flock 9
		printf "%s\t%s\n" "$kind" $(($(date +%s) - start)) >>"$jobs/times"
		awk -F"\t" "{line[NR] = \$0; kind[NR] = \$1; n[\$1]++} END {for (i = 1; i <= NR; i++) if (n[kind[i]]-- <= 20) print line[i]}" \
			"$jobs/times" >"$jobs/times.tmp" && mv "$jobs/times.tmp" "$jobs/times"
	) 9>>"$jobs/times.lock"
}
finish() {
	echo "$1" >"$d/exit.tmp" && mv "$d/exit.tmp" "$d/exit"
}
on_signal() {
	trap "" TERM INT HUP
	kill -TERM -- -$$ 2>/dev/null
	finish "$1"
	exit "$1"
}
trap "on_signal 143" TERM
trap "on_signal 130" INT
trap "on_signal 129" HUP
"$@" &
child=$!
wait "$child"
code=$?
[ "$code" = 0 ] && record
finish "$code"
exit "$code"
'

cmd_start() {
	[ $# -ge 1 ] || die "start NAME -- CMD..."
	local name=$1 d
	d=$(job_dir "$name")
	shift
	[ "${1:-}" = "--" ] && shift
	[ $# -ge 1 ] || die "start $name: no command"
	if [ -d "$d" ]; then
		[ "$(state "$d")" = running ] && die "job $name is still running (pid $(cat "$d/pid")): wait for it or stop it"
		rm -rf "$d.prev"
		mv "$d" "$d.prev"
	fi
	mkdir -p "$d"
	pwd >"$d/cwd"
	printf '%q ' "$@" >"$d/cmd"
	echo >>"$d/cmd"
	date +%s >"$d/start"
	# Read before the launch: a quick job adds its own time.
	local kind usual='' longest=''
	set_kind "$@"
	if [ -n "$kind" ]; then
		echo "$kind" >"$d/kind"
		set_usual "$kind"
	fi
	setsid bash -c "$WRAPPER" job-wrapper "$d" "$@" >"$d/log" 2>&1 </dev/null &
	for _ in $(seq 50); do
		[ -s "$d/pid" ] && break
		sleep 0.1
	done
	[ -s "$d/pid" ] || die "job $name did not start"
	echo "started $name: pid $(cat "$d/pid"), log $d/log"
	if [ -n "$usual" ]; then
		local advice=''
		[ "$usual" -le 100 ] || advice=": wait with run_in_background, \`tools/job.sh wait $name 3600\`"
		echo "usually $(rough "$usual"), up to $(rough "$longest") ($kind)$advice"
	fi
}

# The seconds job folder $1 usually still needs, in $left; false when its kind has no kept time.
set_left() {
	local kind start usual longest
	set_line "$1/kind"
	kind=$line
	[ -n "$kind" ] && set_usual "$kind" || return 1
	set_line "$1/start"
	start=$line
	left=$((usual - ($(date +%s) - start)))
}

cmd_wait() {
	local name='' secs=100 tail_n=15
	while [ $# -gt 0 ]; do
		case $1 in
		--tail)
			tail_n=$2
			shift 2
			;;
		*)
			if [ -z "$name" ]; then name=$1; else secs=$1; fi
			shift
			;;
		esac
	done
	[ -n "$name" ] || die "wait NAME [SECONDS] [--tail N]"
	[[ $secs =~ ^[0-9]+$ ]] || die "SECONDS must be a number"
	[ "$secs" -gt 3600 ] && secs=3600
	# An agent's shell may stop waiting before the deadline (plan job-wait-limit). stderr: callers read stdout.
	[ "$secs" -gt 110 ] && echo "note: a foreground call may be cut off before $secs s: wait 100 and call again, or run_in_background" >&2
	local d s left line
	d=$(job_dir "$name")
	[ -d "$d" ] || die "no job $name (tools/job.sh status)"
	local deadline=$((SECONDS + secs))
	while :; do
		s=$(state "$d")
		case $s in
		done)
			local code
			code=$(cat "$d/exit")
			echo "done: $name, exit $code, $(age_of "$d"), log $d/log"
			tail -n "$tail_n" "$d/log"
			exit "$code"
			;;
		died | none)
			echo "died: $name, no exit code (killed hard?), $(age_of "$d"), log $d/log"
			tail -n "$tail_n" "$d/log"
			exit 125
			;;
		esac
		# A foreground wait on a long job: say so at once, and only once (who has nothing else to do calls again and
		# waits). "running:" first: lane.sh goes on waiting on it.
		if [ "$secs" -le 100 ] && [ ! -f "$d/told" ] && set_left "$d" && [ "$left" -gt 100 ]; then
			touch "$d/told"
			echo "running: $name, $(age_of "$d"), usually about $(rough "$left") more: not waiting now. Run" \
				"\`tools/job.sh wait $name 3600\` with run_in_background (nothing else to do as a subagent: call this again)"
			exit 124
		fi
		if [ "$SECONDS" -ge "$deadline" ]; then
			echo "running: $name, $(age_of "$d"), log $(log_lines "$d") lines, last: $(last_line "$d")"
			exit 124
		fi
		sleep 0.5
	done
}

cmd_status() {
	local d name s n path now start line state age
	if [ $# -ge 1 ]; then
		set -- "$(job_dir "$1")"
		[ -d "$1" ] || die "no job ${1##*/}"
	else
		set -- "$JOBS"/*/
	fi
	# Read for all jobs at once, not with a few processes per job: a thousand kept ones took 54 s.
	local -A ended=() lines=()
	set -- "${@%/}"
	while read -r n path; do ended[$path]=$n; done < <(printf '%s/exit\0' "$@" | xargs -0 stat -c '%Y %n' 2>/dev/null)
	while read -r n path; do lines[$path]=$n; done < <(printf '%s/log\0' "$@" | xargs -0 wc -l 2>/dev/null)
	now=$(date +%s)
	for d in "$@"; do
		[ -d "$d" ] || continue
		name=${d##*/}
		set_state "$d"
		s=$state
		if [ "$s" = 'done' ]; then
			set_line "$d/exit"
			s="exit $line"
			# A job that ended after the times were read.
			[ -n "${ended[$d/exit]:-}" ] || ended[$d/exit]=$now
		fi
		set_line "$d/start"
		start=${line:-$(stat -c %Y "$d" 2>/dev/null || echo "$now")}
		set_age $((${ended[$d/exit]:-$now} - start))
		set_line "$d/cwd"
		printf '%-24s %-9s %8s %6s lines  %s\n' "$name" "$s" "$age" "${lines[$d/log]:-0}" "$line"
	done
}

cmd_log() {
	[ $# -ge 1 ] || die "log NAME [N]"
	local d
	d=$(job_dir "$1")
	[ -f "$d/log" ] || die "no job $1"
	tail -n "${2:-40}" "$d/log"
}

cmd_stop() {
	[ $# -ge 1 ] || die "stop NAME"
	local d
	d=$(job_dir "$1")
	[ "$(state "$d")" = running ] || die "job $1 is not running"
	kill -TERM "$(cat "$d/pid")"
	for _ in $(seq 50); do
		[ -f "$d/exit" ] && break
		sleep 0.1
	done
	echo "stopped $1: exit $(cat "$d/exit" 2>/dev/null || echo '?')"
}

# The pids of this shell and its parents: reap never lists them.
ancestors() {
	local p=$$
	while [ "$p" -gt 1 ]; do
		echo "$p"
		p=$(ps -o ppid= -p "$p" | tr -d ' ')
		[ -n "$p" ] || break
	done
}

kill_tree() {
	local p=$1 c
	for c in $(ps -o pid= --ppid "$p"); do kill_tree "$c"; done
	kill -TERM "$p" 2>/dev/null
}

cmd_reap() {
	local kill=0 min_age=${REAP_AGE:-900} found=0
	[ "${1:-}" = --kill ] && kill=1
	local skip pid etimes args cwd
	skip=" $(ancestors | tr '\n' ' ') "
	while read -r pid etimes args; do
		[[ $skip == *" $pid "* ]] && continue
		[[ -n ${REAP_ONLY:-} && $args != *"$REAP_ONLY"* ]] && continue # tests: only their own processes
		# Wait loops in the agents' shells (their command line sources a shell snapshot).
		if [[ $args == *shell-snapshots* ]] && [[ $args =~ (until|while)[[:space:]].*sleep ]] && [ "$etimes" -ge "$min_age" ]; then
			echo "loop     pid $pid, $(human "$etimes"): ${args:0:200}"
			found=1
			[ $kill = 1 ] && kill_tree "$pid"
			continue
		fi
		cwd=$(readlink "/proc/$pid/cwd" 2>/dev/null) || continue
		if [[ $cwd == *" (deleted)" ]]; then
			echo "deleted  pid $pid, $(human "$etimes"), in $cwd: ${args:0:160}"
			found=1
			[ $kill = 1 ] && kill_tree "$pid"
		fi
	done < <(ps -u "$(id -u)" -o pid=,etimes=,args=)
	# Orphaned Xvfb servers (plan xvfb-orphans): no xvfb-run parent, so no run owns them (a live xvfb-run parent: another agent's run).
	local ppid parent
	while read -r pid ppid etimes comm args; do
		[ "$comm" = Xvfb ] || continue
		[[ -n ${REAP_ONLY:-} && $args != *"$REAP_ONLY"* ]] && continue
		parent=$(ps -o comm= -p "$ppid" 2>/dev/null)
		[ "$parent" = xvfb-run ] && continue
		echo "xvfb     pid $pid, $(human "$etimes"), parent ${parent:-gone} ($ppid): ${args:0:120}"
		found=1
		[ $kill = 1 ] && kill -TERM "$pid" 2>/dev/null
	done < <(ps -u "$(id -u)" -o pid=,ppid=,etimes=,comm=,args=)
	local d state
	for d in "$JOBS"/*/; do
		d=${d%/}
		[ -d "$d" ] && set_state "$d" && [ "$state" = running ] || continue
		cwd=$(cat "$d/cwd" 2>/dev/null)
		[ -d "$cwd" ] && continue
		echo "job      ${d##*/}, pid $(cat "$d/pid"), $(age_of "$d"), folder gone: $cwd"
		found=1
		[ $kill = 1 ] && kill -TERM "$(cat "$d/pid")" 2>/dev/null
	done
	if [ $found = 0 ]; then
		echo "nothing to reap"
	elif [ $kill = 0 ]; then
		echo "(tools/job.sh reap --kill kills them)"
	fi
}

cmd_clean() {
	local d state n=0
	for d in "$JOBS"/*/; do
		d=${d%/}
		[ -d "$d" ] || continue
		set_state "$d"
		[ "$state" = running ] && continue
		# The folder's time is its last new file: the exit file, or the start of a job that died.
		[ -n "$(find "$d" -maxdepth 0 -mmin +1440)" ] || continue
		rm -rf "$d"
		n=$((n + 1))
	done
	echo "removed $n finished jobs older than a day"
}

cmd=${1:-}
[ $# -ge 1 ] && shift
case $cmd in
start) cmd_start "$@" ;;
wait) cmd_wait "$@" ;;
status) cmd_status "$@" ;;
log) cmd_log "$@" ;;
stop) cmd_stop "$@" ;;
reap) cmd_reap "$@" ;;
clean) cmd_clean "$@" ;;
*) sed -n '2,17p' "$0" | sed 's/^# \{0,1\}//' && exit 2 ;;
esac
