#pragma once

struct GLFWwindow;

namespace render
{
    class GaussianRenderer;
}

void runRenderBenchmarks(GLFWwindow* window, render::GaussianRenderer& renderer);