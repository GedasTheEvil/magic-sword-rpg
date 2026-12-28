#ifndef PLOT_ROW_H
#define PLOT_ROW_H

#include <string>

// A row of plot_buildings.tsv (plan map-stages, design.md Maps; tables.h loads it): what may stand on a plot.
struct PlotBuildingRow {
	std::string building; // a buildings.tsv row: its door's screen, its keeper, its picture
	std::string built, burnt; // decor.tsv rows: how it stands, how it stands once burnt; burnt empty: it cannot burn
	std::string scaffold; // decor.tsv row: how it goes up
	int days = 0; // from the order to its door open
	float door = 0.f; // its door, metres from the plot's middle to the front
	int line = 0;
};

// decor.tsv rows: the ruin every plot starts as; the scaffold and the burnt walls of a building that names none.
constexpr const char* PLOT_RUIN = "plot_ruin";
constexpr const char* PLOT_SCAFFOLD = "plot_scaffold";
constexpr const char* PLOT_BURNT = "plot_burnt";
constexpr const char* PLOT_NEVER = "never"; // a row's `burnt`: of stone (plan fort-church)

#endif
