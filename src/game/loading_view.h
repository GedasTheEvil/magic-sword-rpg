#ifndef LOADING_VIEW_H
#define LOADING_VIEW_H

// The loading screen (plan loading-screen): the screen ground, "Loading", the map's name and a progress bar, in the
// shared UI look (ui_draw.h). Its layout and progress fraction are GL-free (src/core/loading_layout.h).

#include "gl_window.h"
#include "../render/font.h"
#include <cstdint>
#include <string>

class LoadingView {
  public:
	// Over the whole resX x resY window (glViewport set here). Its fonts go with it: destroy it before the GL context.
	void draw(const std::string& name, float fraction, int resX, int resY);

  private:
	Font title_, heading_, body_, small_;
	int fontGeneration_ = -1;
};

// The screen up while a load runs: each step() counts one done and pumps the window's events, so the window never
// goes "not responding"; it redraws and swaps only when ui::loadingRedraw says so (plan fast-loading: about every
// 33 ms, and on the last step). A quit request sets quit(): the caller ends the game once the load returns.
class LoadingScreen {
  public:
	LoadingScreen(const GlWindow& window, std::string name, int total)
		: window_(window), name_(std::move(name)), total_(total) {}
	void setTotal(int total) { total_ = total; }
	void step(); // one more done
	void draw(); // the bar as it stands (before any step: empty)
	[[nodiscard]] bool quit() const { return quit_; }

  private:
	const GlWindow& window_;
	std::string name_;
	int total_;
	int done_ = 0;
	uint64_t lastDrawMs_ = 0;
	bool quit_ = false;
	LoadingView view_;
};

#endif
