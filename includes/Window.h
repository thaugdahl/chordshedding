#ifndef WINDOW_H_UIHZN1QO
#define WINDOW_H_UIHZN1QO

#include <SDL3/SDL.h>

template <class Strategy>
class Window {


    Strategy impl;
};

class SDLWindow {

    SDLWindow(const std::string &title) {

    }


    SDLWindow *window;
};

#endif /* end of include guard: WINDOW_H_UIHZN1QO */
