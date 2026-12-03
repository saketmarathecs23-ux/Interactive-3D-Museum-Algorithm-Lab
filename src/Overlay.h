#ifndef OVERLAY_H
#define OVERLAY_H

#include <string>

// Extra 2-D screen elements drawn over the museum.
namespace overlay {

void help(int width, int height);
void subtitle(int width, int height, const std::string& text);
void modeBanner(int width, int height, const std::string& text);
void forceMeter(int width, int height, float newtons, float maxNewtons, float dentMetres);
void bumpFlash(int width, int height, float strength);
void stereoCrosshairs(int width, int height);

} // namespace overlay

#endif // OVERLAY_H
