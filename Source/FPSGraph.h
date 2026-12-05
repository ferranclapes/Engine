#pragma once

#include <array>

class FPSGraph
{
public:
	void update();
	void draw(bool asWindow);
	void toggle() { visible = !visible; }

private:
	static constexpr int NUM_SAMPLES = 100;

	std::array<float, NUM_SAMPLES> fpsSamples{};
	std::array<float, NUM_SAMPLES> msSamples{};
	int next = 0;
	bool visible = true;
	float fpsScaleMax = 60.0f;
	float msScaleMax = 16.0f;

private:
	void drawContents();
};

