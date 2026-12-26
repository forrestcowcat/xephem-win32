// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
#pragma once
#include "win32rhi.h"
namespace win32rhi {
namespace vulkan {
bool start(bool, std::string&);
void stop();
const char* info();
Presenter* createPresenter(void*, std::string&);
}
namespace gles {
bool start(bool, std::string&);
void stop();
const char* info();
Presenter* createPresenter(void*, std::string&);
}
namespace metal {
bool start(bool, std::string&);
void stop();
const char* info();
Presenter* createPresenter(void*, std::string&);
}
}
