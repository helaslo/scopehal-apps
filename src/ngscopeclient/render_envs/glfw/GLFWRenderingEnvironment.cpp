/***********************************************************************************************************************
*                                                                                                                      *
* libscopehal                                                                                                          *
*                                                                                                                      *
* Copyright (c) 2012-2026 Andrew D. Zonenberg and contributors                                                         *
* All rights reserved.                                                                                                 *
*                                                                                                                      *
* Redistribution and use in source and binary forms, with or without modification, are permitted provided that the     *
* following conditions are met:                                                                                        *
*                                                                                                                      *
*    * Redistributions of source code must retain the above copyright notice, this list of conditions, and the         *
*      following disclaimer.                                                                                           *
*                                                                                                                      *
*    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the       *
*      following disclaimer in the documentation and/or other materials provided with the distribution.                *
*                                                                                                                      *
*    * Neither the name of the author nor the names of any contributors may be used to endorse or promote products     *
*      derived from this software without specific prior written permission.                                           *
*                                                                                                                      *
* THIS SOFTWARE IS PROVIDED BY THE AUTHORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED   *
* TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL *
* THE AUTHORS BE HELD LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES        *
* (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR       *
* BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT *
* (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE       *
* POSSIBILITY OF SUCH DAMAGE.                                                                                          *
*                                                                                                                      *
***********************************************************************************************************************/

/**
	@file
	@author Hegyi László <helaslo@helaslo.net>
	@brief Implementation of ActionProvider
 */

#include "scopehal.h"
#include <imgui/backends/imgui_impl_glfw.cpp>
#include "GLFWRenderingEnvironment.h"
#include <nfd.h>

#include "nfd_glfw3.h"

#include <GLFW/glfw3.h>

using namespace std;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
std::optional<std::string> checkForGLFWErrors(std::function<void()> f);

std::optional<std::string> checkForGLFWErrors(std::function<void()> f)
{
	//Clear error code
	glfwGetError(nullptr);
	assert(f);
	f();
	const char* errStr;
	if(int ret = glfwGetError(&errStr); ret != GLFW_NO_ERROR)
	{
		return errStr;
	}
	return std::nullopt;
}

bool GLFWRenderingEnvironment::PerformInitialSetup()
{
	LogDebug("Initializing glfw %s\n", glfwGetVersionString());
	glfwInitHint(GLFW_JOYSTICK_HAT_BUTTONS, GLFW_FALSE);
	glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE);
	if(!glfwInit())
	{
		LogError("glfw init failed\n");
		return false;
	}
	if(!glfwVulkanSupported())
	{
		LogError("glfw vulkan support not available\n");
		return false;
	}
	return true;
}

std::optional<std::vector<const char*>> GLFWRenderingEnvironment::GetNecessaryVulkanExtensions()
{
	std::vector<const char*> extensions;
	uint32_t glfwRequiredCount = 0;
	auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwRequiredCount);
	if(glfwRequiredCount == 0)
		return std::nullopt;
	for(unsigned i = 0; i < glfwRequiredCount; ++i)
	{
		extensions.emplace_back(glfwExtensions[i]);
	}
	return extensions;
}

void GLFWRenderingEnvironment::TerminateRenderingEnvironment()
{
	glfwTerminate();
}

GLFWRenderingEnvironment::~GLFWRenderingEnvironment()
{
}

std::optional<std::shared_ptr<AbstractRenderingEnvironment::Window>> GLFWRenderingEnvironment::CreateWindow(
	unsigned width, unsigned height, const std::string& title)
{
	GLFWRenderWindow window = GLFWRenderWindow(width, height, title);
	return std::make_shared<GLFWRenderWindow>(std::move(window));
}

std::optional<unsigned> GLFWRenderingEnvironment::GetPrimaryMonitorRefreshRate()
{
	auto mon = glfwGetPrimaryMonitor();
	if(!mon)
	{
		return std::nullopt;
	}
	if(auto mode = glfwGetVideoMode(mon))
		return mode->refreshRate;
	return std::nullopt;
}

GLFWRenderWindow::GLFWRenderWindow(unsigned width, unsigned height, const std::string& title)
	: m_windowHandle(nullptr)
	, m_fullscreen(false)
	, m_windowedX(0)
	, m_windowedY(0)
	, m_windowedWidth(0)
	, m_windowedHeight(0)
{
	//Don't create an OpenGL context - we use Vulkan
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	//Don't move the mouse pointer when creating fullscreen windows
	glfwWindowHint(GLFW_CENTER_CURSOR, GLFW_FALSE);
	//Scale the initial window size by the monitor DPI
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
	m_windowHandle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
	if(!m_windowHandle)
	{
		LogError("glfw window creation failed\n");
		throw std::runtime_error("GLFW window creation failed");
	}
}

bool GLFWRenderWindow::InitForVulkan(bool installCallbacks)
{
#ifdef __linux
	LogDebug("GLFW platform %s Wayland. \r\n", ImGui_ImplGlfw_IsWayland() ? "is" : "is not");
#endif
	return ImGui_ImplGlfw_InitForVulkan(m_windowHandle, installCallbacks);
}

bool GLFWRenderWindow::UpdateWindowTitle(const std::string& newTitle)
{
	return !checkForGLFWErrors([this, &newTitle] { glfwSetWindowTitle(m_windowHandle, newTitle.c_str()); });
}

bool GLFWRenderWindow::UpdateWindowSize(unsigned width, unsigned height)
{
	return !checkForGLFWErrors([&] { glfwSetWindowSize(m_windowHandle, width, height); });
	;
}

bool GLFWRenderWindow::GetFrameBufferSize(unsigned& width, unsigned& height)
{
	int width_l, height_l;
	if(auto fbQueryErr = checkForGLFWErrors([&] { glfwGetFramebufferSize(m_windowHandle, &width_l, &height_l); });
		fbQueryErr)
	{
		return false;
	}
	if(width_l == 0 && height_l == 0)
	{
		return false;
	}
	width = width_l;
	height = height_l;
	return true;
}

std::shared_ptr<vk::raii::SurfaceKHR> GLFWRenderWindow::GetVulkanSurface(
	std::unique_ptr<vk::raii::Instance>& vkInstance)
{
	VkSurfaceKHR surface;
	if(VK_SUCCESS != glfwCreateWindowSurface(**g_vkInstance, m_windowHandle, nullptr, &surface))
	{
		const char* err;
		glfwGetError(&err);
		LogError("Error while creating surface: %s\n", err);
		return {};
	}
	return std::make_shared<vk::raii::SurfaceKHR>(*vkInstance, surface);
}

bool GLFWRenderWindow::RequestClose()
{
	return true;
}

bool GLFWRenderWindow::ShallClose()
{
	return glfwWindowShouldClose(m_windowHandle);
}

void GLFWRenderWindow::Destroy()
{
	glfwDestroyWindow(m_windowHandle);
}

void GLFWRenderWindow::ShutdownImGUI()
{
	ImGui_ImplGlfw_Shutdown();
}

void GLFWRenderWindow::NewFrame()
{
	ImGui_ImplGlfw_NewFrame();
}

bool GLFWRenderWindow::IsMinimized()
{
	return glfwGetWindowAttrib(m_windowHandle, GLFW_ICONIFIED) == GLFW_TRUE;
}

std::optional<nfdwindowhandle_t> GLFWRenderWindow::GetNFDWindowHandle()
{
	nfdwindowhandle_t ret;
	//FIXME this fails under wayland, somehow signal up the chain that a fallback shall be used
	if(!NFD_GetNativeWindowFromGLFWWindow(m_windowHandle, &ret))
	{
		return std::nullopt;
	}
	return ret;
}

void GLFWRenderWindow::SetIconSet(
	const std::vector<std::shared_ptr<const AbstractRenderingEnvironment::NativeImage>>& newIcons)
{
	std::vector<GLFWimage> newImageSet;
	auto pixelArrays = std::vector<std::vector<uint8_t>>();
	for(auto& icon : newIcons)
	{
		assert(icon);	 //Shall not receive nullptr
		pixelArrays.emplace_back(icon->GetRawPixelsLeftToRightTopToBottom());
		newImageSet.emplace_back(icon->GetWidth(), icon->GetHeight(), pixelArrays.back().data());
	}

	if(auto iconSetError =
			checkForGLFWErrors([&] { glfwSetWindowIcon(m_windowHandle, newImageSet.size(), newImageSet.data()); });
		iconSetError)
	{
		LogWarning("Failed to load icons for GLFW: %s\n", iconSetError->c_str());
	}
	else
	{
		LogDebug("Successuflly loaded %lu icons for the window\n", newIcons.size());
	}
}
void GLFWRenderWindow::SetFullscreen(bool fullscreen)
{
	if(fullscreen)
	{
		LogTrace("Entering fullscreen mode\n");
		LogIndenter li;

		int windowHeight, windowWidth = 0;

		if(auto sizeQueryErr =
				checkForGLFWErrors([&] { glfwGetFramebufferSize(m_windowHandle, &windowWidth, &windowHeight); });
			sizeQueryErr)
		{
			LogWarning("Failed to get framebuffer size: %s\n", sizeQueryErr->c_str());
			return;
		}
		m_windowedWidth = windowWidth;
		m_windowedHeight = windowHeight;

		int x, y;

		glfwGetWindowPos(m_windowHandle, &x, &y);
		m_windowedX = x;
		m_windowedY = y;
		LogTrace("Our window is at (%d, %d)\n", m_windowedX, m_windowedY);

		//Find the centroid of our window
		int centerX = m_windowedX + windowWidth / 2;
		int centerY = m_windowedY + windowHeight / 2;

		//Which monitor are we on?
		int count = 0;
		GLFWmonitor** monitors = nullptr;
		if(auto monitorQueryErr = checkForGLFWErrors([&] { monitors = glfwGetMonitors(&count); }); monitorQueryErr)
		{
			LogError("Failed to get monitors: %s\n", monitorQueryErr->c_str());
			return;
		}
		for(int i = 0; i < count; i++)
		{
			auto& monitor = monitors[i];
			int xPos = 0, yPos = 0;
			if(const auto monitorPosQueryError = checkForGLFWErrors([&] { glfwGetMonitorPos(monitor, &xPos, &yPos); });
				monitorPosQueryError)
			{
				LogWarning("Failed to get monitor position: %s\n", monitorPosQueryError->c_str());
				continue;
			}
			const GLFWvidmode* mode;
			if(const auto monitorModeQueryError = checkForGLFWErrors([&] { mode = glfwGetVideoMode(monitor); });
				monitorModeQueryError)
			{
				LogWarning("Failed to get monitor video mode: %s\n", monitorModeQueryError->c_str());
				continue;
			}
			LogTrace("Monitor %d is at (%d, %d), (%d x %d)\n", i, xPos, yPos, mode->width, mode->height);
			LogIndenter li2;

			if((centerX >= xPos) && (centerY >= yPos) && (centerX < (xPos + mode->width)) &&
				(centerY < (yPos + mode->height)))
			{
				LogTrace("We are on this monitor\n");

				if(auto setWindowMonitorStatus = checkForGLFWErrors(
					   [&]
					   {
						   glfwSetWindowMonitor(
							   m_windowHandle, monitors[i], 0, 0, mode->width, mode->height, GLFW_DONT_CARE);
					   });
					setWindowMonitorStatus)
				{
					LogWarning("Failed to set window monitor: %s\n", setWindowMonitorStatus->c_str());
					continue;
				}
				m_fullscreen = true;
			}
		}
	}
	else
	{
		LogTrace("Leaving fullscreen mode\n");

		glfwSetWindowMonitor(
			m_windowHandle, nullptr, m_windowedX, m_windowedY, m_windowedWidth, m_windowedHeight, GLFW_DONT_CARE);
		m_fullscreen = false;
	}
}
bool GLFWRenderWindow::IsFullscreen()
{
	return m_fullscreen;
}
