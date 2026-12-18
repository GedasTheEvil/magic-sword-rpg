#ifndef SHOT_H
#define SHOT_H

// A headless check's picture (--shot, docs/testing.md): the frame drawn, read back and written as a PNG.

#include <string>

// The back buffer's width x height pixels to `path`; false when the file was not written.
bool WriteShot(const std::string& path, int width, int height);
// After a frame of a --shot run: once `frame` reached `frames`, the shot written, "Wrote FILE" printed and `status`
// set (0, or 1 when it failed). True then: the run ends.
bool ShotTaken(const std::string& path, int frames, int& frame, int width, int height, int& status);

#endif
