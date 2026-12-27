#pragma once

#include"../Module.h"

class ImGuiPass;
class Exercise1 : public Module
{
private:
	std::unique_ptr<ImGuiPass> gui;

public:
	bool init() override;
	virtual void render() override;
};