#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"

class ReadableSystem
{
public:
    ReadableSystem()
    {
    }

    void step();

private:
    ~ReadableSystem() = default;
}; 