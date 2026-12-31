#include "WEB_CanvasWindow.hpp"
#include "WEB_CanvasInputManager.hpp"
#include <emscripten/emscripten.h>
#include <iostream>

namespace Pretop::Window
{
    namespace
    {
        CanvasWindow *activeCanvasWindow = nullptr;

        EM_JS(void, startCanvasResizeObserver, (), {
            const canvas = document.querySelector("#canvas");
            if (!canvas) {
                console.error("Pretop: unable to observe canvas resize; #canvas was not found.");
                return;
            }

            if (Module.pretopCanvasResizeObserver) {
                Module.pretopCanvasResizeObserver.disconnect();
            }

            let observedWidth = -1;
            let observedHeight = -1;
            Module.pretopCanvasResizeObserver = new ResizeObserver((entries) => {
                const entry = entries[0];
                const dpr = window.devicePixelRatio || 1;
                const width = Math.round(entry.contentRect.width * dpr);
                const height = Math.round(entry.contentRect.height * dpr);
                if (width <= 0 || height <= 0 || (width === observedWidth && height === observedHeight)) {
                    return;
                }

                observedWidth = width;
                observedHeight = height;
                if (canvas.width !== width) canvas.width = width;
                if (canvas.height !== height) canvas.height = height;
                Module._pretop_canvas_resized(width, height);
            });
            Module.pretopCanvasResizeObserver.observe(canvas);
        });

        EM_JS(void, stopCanvasResizeObserver, (), {
            if (Module.pretopCanvasResizeObserver) {
                Module.pretopCanvasResizeObserver.disconnect();
                Module.pretopCanvasResizeObserver = undefined;
            }
        });
    }

    extern "C" EMSCRIPTEN_KEEPALIVE void pretop_canvas_resized(int width, int height)
    {
        if (!activeCanvasWindow || width <= 0 || height <= 0)
        {
            return;
        }

        auto *window = activeCanvasWindow;
        const auto resizedWidth = static_cast<unsigned int>(width);
        const auto resizedHeight = static_cast<unsigned int>(height);
        if (window->Width == resizedWidth && window->Height == resizedHeight)
        {
            return;
        }

        window->Width = resizedWidth;
        window->Height = resizedHeight;
        if (window->_onResize)
        {
            window->_onResize(resizedWidth, resizedHeight);
        }
    }

    // EM_JS(void, setDocumentTitle, (const char *title), {
    //     const myTitle = UTF8ToString(title);
    //     console.log("New document title:", myTitle);
    //     document.title = myTitle;
    // });

    CanvasWindow::~CanvasWindow()
    {
        if (activeCanvasWindow == this)
        {
            stopCanvasResizeObserver();
            activeCanvasWindow = nullptr;
        }
    }

    CanvasWindow::CanvasWindow(unsigned int width, unsigned int height, std::string title) : Window(width, height, title)
    {
        this->Width = width;
        this->Height = height;
        this->_title = std::move(title);
        // setDocumentTitle(this->_title.c_str());

        this->Input = std::make_unique<CanvasInputManager>();
        activeCanvasWindow = this;
    }

    CanvasWindow::CanvasWindow(std::string title) : CanvasWindow(DefaultWidth, DefaultHeight, title) {}

    void CanvasWindow::SetOnTick(Window::TickCallback callback)
    {
        this->_onTick = callback;
    }

    void CanvasWindow::SetOnExit(Window::ExitCallback callback)
    {
        this->_onExit = callback;
    }

    void CanvasWindow::SetOnResize(Window::ResizeCallback callback)
    {
        this->_onResize = std::move(callback);
        activeCanvasWindow = this;
        startCanvasResizeObserver();
    }

    void CanvasWindow::Run()
    {
        em_arg_callback_func callback = [](void *data)
        {
            auto *self = static_cast<CanvasWindow *>(data);
            std::chrono::time_point now = std::chrono::steady_clock::now();
            double dtSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(now - self->_lastFrame).count();
            if (!self->_cursorShouldBeEnabled && self->IsCursorEnabled())
            {
                self->DisableCursor();
            }
            self->_lastFrame = now;
            self->Input->Pump();
            self->_onTick(dtSeconds);
        };
        emscripten_set_main_loop_arg(callback, this, 0, 1);
    }

    bool CanvasWindow::IsInitialized()
    {
        return true;
    }

    WGPUSurface CanvasWindow::GetSurface(WGPUInstance instance)
    {
        WGPUEmscriptenSurfaceSourceCanvasHTMLSelector canvasSelector = WGPU_EMSCRIPTEN_SURFACE_SOURCE_CANVAS_HTML_SELECTOR_INIT;
        canvasSelector.chain.sType = WGPUSType_EmscriptenSurfaceSourceCanvasHTMLSelector;
        std::string canvasId = "canvas";
        canvasSelector.selector = WGPUStringView{
            /* data */ canvasId.c_str(),
            /* length */ canvasId.length(),
        };
        WGPUSurfaceDescriptor desc = WGPU_SURFACE_DESCRIPTOR_INIT;
        desc.nextInChain = &canvasSelector.chain;
        return wgpuInstanceCreateSurface(instance, &desc);
    }

    void CanvasWindow::DisableCursor()
    {
        this->_cursorShouldBeEnabled = false;
        emscripten_request_pointerlock("canvas", false);
    }

    void CanvasWindow::EnableCursor()
    {
        this->_cursorShouldBeEnabled = true;
        emscripten_exit_pointerlock();
    }

    bool CanvasWindow::IsCursorEnabled()
    {
        EmscriptenPointerlockChangeEvent status{};

        if (emscripten_get_pointerlock_status(&status) == EMSCRIPTEN_RESULT_SUCCESS)
        {
            return !status.isActive;
        }

        return false;
    }
} // namespace Pretop::Window
