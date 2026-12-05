#include "Globals.h"

#include "FPSGraph.h"

#include "Application.h"

void FPSGraph::update()
{
	const float fps = app->getFPS();
	const float ms = app->getAvgElapsedMs();
	if (!std::isfinite(fps) || fps < 0.0f ) return;
	if (!std::isfinite(ms) || ms < 0.0f ) return;

	fpsSamples[next] = fps;
	msSamples[next] = ms;
	next = (next + 1) % NUM_SAMPLES;
}

void FPSGraph::draw(bool asWindow)
{
	if (asWindow)
	{
		ImGui::SetNextWindowSize(ImVec2(340, 280), ImGuiCond_FirstUseEver);

		if (ImGui::Begin("Performance", &visible))
			drawContents();

		ImGui::End();
	}
	else
	{
		if (ImGui::CollapsingHeader("Performance"))
		{
			drawContents();
		}
	}
}

void FPSGraph::drawContents()
{
	const int last = (next + NUM_SAMPLES - 1) % NUM_SAMPLES;

	char title[25];
	sprintf_s(title, 25, "Framerate %.1f", fpsSamples[last]);
	ImGui::PlotHistogram("##framerate", fpsSamples.data(), NUM_SAMPLES, next, title, 0.0f, 100.0f, ImVec2(310, 100));

	sprintf_s(title, 25, "Milliseconds %0.1f ms", msSamples[last]);
	ImGui::PlotHistogram("##milliseconds", msSamples.data(), NUM_SAMPLES, next, title, 0.0f, 40.0f, ImVec2(310, 100));

}
