#ifndef EDGEUNADOPTEDCONTROLLER_HPP
#define EDGEUNADOPTEDCONTROLLER_HPP

#include "switch.hpp"

#ifdef EDGEWEBVIEW

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <wrl/client.h>

template <class Controller>
class EdgeUnadoptedControllerOf {
public:
    explicit EdgeUnadoptedControllerOf(Controller *controller)
        : m_Controller(controller)
    {
    }

    ~EdgeUnadoptedControllerOf(){
        if(m_Controller) m_Controller->Close();
    }

    EdgeUnadoptedControllerOf(const EdgeUnadoptedControllerOf&) = delete;
    EdgeUnadoptedControllerOf &operator=(const EdgeUnadoptedControllerOf&) = delete;
    EdgeUnadoptedControllerOf(EdgeUnadoptedControllerOf&&) = delete;
    EdgeUnadoptedControllerOf &operator=(EdgeUnadoptedControllerOf&&) = delete;

    Controller *Get() const { return m_Controller.Get();}
    bool IsHeld() const { return m_Controller;}

    Microsoft::WRL::ComPtr<Controller> Take(){
        Microsoft::WRL::ComPtr<Controller> taken;
        taken.Swap(m_Controller);
        return taken;
    }

private:
    Microsoft::WRL::ComPtr<Controller> m_Controller;
};

template <class ViewPointer, class Controller, class Adopt, class Fail>
void EdgeSettleControllerArrival(const ViewPointer &view, bool succeeded,
                                 Controller *controller,
                                 Adopt adopt, Fail fail){
    if(!succeeded || !controller){
        if(view) fail();
        return;
    }
    EdgeUnadoptedControllerOf<Controller> made(controller);
    if(!view) return;
    adopt(made);
}

template <class Controller>
class EdgeWarmControllerOf {
public:
    enum class Window { Keep, Destroy };

    bool Begin(){
        if(m_Stopped || m_Begun) return false;
        m_Begun = true;
        m_Requesting = true;
        m_WindowUp = true;
        return true;
    }

    Window RequestFailed(){
        m_Requesting = false;
        m_Stopped = true;
        return LetWindowGo();
    }

    Window Arrived(EdgeUnadoptedControllerOf<Controller> &made){
        m_Requesting = false;
        if(m_Stopped || !made.IsHeld()){
            m_Stopped = true;
            return LetWindowGo();
        }
        m_Held = made.Take();
        return Window::Keep;
    }

    Window Stop(){
        m_Stopped = true;
        if(m_Requesting) return Window::Keep;
        Microsoft::WRL::ComPtr<Controller> held;
        held.Swap(m_Held);
        const Window window = LetWindowGo();
        if(held) held->Close();
        return window;
    }

    bool IsStopped() const { return m_Stopped;}
    bool IsRequesting() const { return m_Requesting;}
    bool IsHeld() const { return m_Held;}

private:
    Window LetWindowGo(){
        if(!m_WindowUp) return Window::Keep;
        m_WindowUp = false;
        return Window::Destroy;
    }

    Microsoft::WRL::ComPtr<Controller> m_Held;
    bool m_Begun = false;
    bool m_Requesting = false;
    bool m_Stopped = false;
    bool m_WindowUp = false;
};

#endif

#endif
