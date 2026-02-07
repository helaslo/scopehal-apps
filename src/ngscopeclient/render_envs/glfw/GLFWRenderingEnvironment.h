/***********************************************************************************************************************
*                                                                                                                      *
* libscopehal                                                                                                          *
*                                                                                                                      *
* Copyright (c) 2012-2024 Andrew D. Zonenberg and contributors                                                         *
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
	@author Hegyi László
	@brief Declaration of ActionProvider
	@ingroup core
 */
#ifndef GLFWRenderingEnvironment_h
#define GLFWRenderingEnvironment_h

#include "AbstractRenderingEnvironment.h"
#include "ScopeHalExpected.hpp"

#include <optional>
#include <string>
#include <vector>
#include <GLFW/glfw3.h>

/**
	@brief Abstract base for objects (usually filters) which provide a series of actions a user can perform.
	@ingroup core

	Actions are identified by ASCII text names, which must be unique within a given object.

	Most objects provide only one or two actions, so a reasonable user interface is one button per action.
 */
class GLFWRenderingEnvironment : public AbstractRenderingEnvironment
{
public:
	bool PerformInitialSetup() override;
	std::optional<std::vector<const char*>> GetNecessaryVulkanExtensions() override;
	void TerminateRenderingEnvironment() override;
	~GLFWRenderingEnvironment() override;
	std::optional<std::shared_ptr<Window>> CreateWindow(
		unsigned width, unsigned height, const std::string& title) override;
	std::optional<unsigned> GetPrimaryMonitorRefreshRate() override;
};

class GLFWRenderWindow : public AbstractRenderingEnvironment::Window
{
	friend GLFWRenderingEnvironment;

protected:
	GLFWwindow* m_windowHandle;
	GLFWRenderWindow(unsigned width, unsigned height, const std::string& title);
	std::vector<std::shared_ptr<const AbstractRenderingEnvironment::NativeImage>> m_currentIcons;
	std::vector<GLFWimage> m_iconImages;

	///@brief Fullscreen flag
	bool m_fullscreen;

	///@brief Saved position before we went fullscreen
	int m_windowedX;

	///@brief Saved position before we went fullscreen
	int m_windowedY;

	///@brief Saved size before we went fullscreen
	int m_windowedWidth;

	///@brief Saved size before we went fullscreen
	int m_windowedHeight;

public:
	bool InitForVulkan(bool installCallbacks) override;
	bool UpdateWindowTitle(const std::string& newTitle) override;
	bool UpdateWindowSize(unsigned width, unsigned height) override;
	bool GetFrameBufferSize(unsigned& width, unsigned& height) override;
	std::shared_ptr<vk::raii::SurfaceKHR> GetVulkanSurface(std::unique_ptr<vk::raii::Instance>& vkInstance) override;
	bool RequestClose() override;
	bool ShallClose() override;
	void Destroy() override;
	void ShutdownImGUI() override;
	void NewFrame() override;
	bool IsMinimized() override;
	std::optional<nfdwindowhandle_t> GetNFDWindowHandle() override;
	void SetIconSet(
		const std::vector<std::shared_ptr<const AbstractRenderingEnvironment::NativeImage>>& newIcons) override;
	void SetFullscreen(bool fullscreen) override;
	bool IsFullscreen() override;
};

#endif
