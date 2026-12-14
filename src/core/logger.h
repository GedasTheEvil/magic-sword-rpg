#ifndef LOGGER_H
#define LOGGER_H

#include <chrono>
#include <string>
#include <fstream>
#include <memory>

enum class LogLevel : unsigned char { DEBUG, INFO, WARNING, ERROR };

class Logger {
  private:
	static std::unique_ptr<Logger> instance;
	std::ofstream logFile;

	Logger();

  public:
	static void initialize();
	static void shutdown();

	static void log(LogLevel level, const std::string& category, const std::string& message);
	static void debug(const std::string& category, const std::string& message);
	static void info(const std::string& category, const std::string& message);
	static void warning(const std::string& category, const std::string& message);
	static void error(const std::string& category, const std::string& message);

	// printf-style.
	[[gnu::format(printf, 2, 3)]] static void debugf(const std::string& category, const char* format, ...);
	[[gnu::format(printf, 2, 3)]] static void infof(const std::string& category, const char* format, ...);
	[[gnu::format(printf, 2, 3)]] static void warningf(const std::string& category, const char* format, ...);
	[[gnu::format(printf, 2, 3)]] static void errorf(const std::string& category, const char* format, ...);
};

// Logs "INFO [load] <phase>: N ms" when it goes out of scope (plan fast-loading): one per phase of a load.
class LoadPhase {
  public:
	explicit LoadPhase(std::string phase) : phase_(std::move(phase)), start_(std::chrono::steady_clock::now()) {}
	LoadPhase(const LoadPhase&) = delete;
	LoadPhase& operator=(const LoadPhase&) = delete;
	~LoadPhase();

  private:
	std::string phase_;
	std::chrono::steady_clock::time_point start_;
};

// Convenience macros for different categories
#define LOG_DEBUG(cat, msg) Logger::debug(cat, msg)
#define LOG_INFO(cat, msg) Logger::info(cat, msg)
#define LOG_WARNING(cat, msg) Logger::warning(cat, msg)
#define LOG_ERROR(cat, msg) Logger::error(cat, msg)

#define LOG_DEBUGF(cat, fmt, ...) Logger::debugf(cat, fmt, __VA_ARGS__)
#define LOG_INFOF(cat, fmt, ...) Logger::infof(cat, fmt, __VA_ARGS__)
#define LOG_WARNINGF(cat, fmt, ...) Logger::warningf(cat, fmt, __VA_ARGS__)
#define LOG_ERRORF(cat, fmt, ...) Logger::errorf(cat, fmt, __VA_ARGS__)

#endif // LOGGER_H
