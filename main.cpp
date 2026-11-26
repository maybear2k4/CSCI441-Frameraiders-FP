/*
 *  CSCI 441, Computer Graphics, Fall 2026
 *
 *  Project: A3
 *  File: main.cpp
 *
 *  Description:
 *      This file contains the basic setup to work with GLSL shaders.
 *
 *  Author: Dr. Paone, Colorado School of Mines
 *
 */

#define CSCI441_OPENGL_ENGINE_IMPLEMENTATION
#include "A4Engine.h"

#include <CSCI441/LogUtils.hpp>

//******************************************************************************
// Our main function
int main() {
    CSCI441::LogUtils::setLogFilename("A3.log");
    CSCI441::LogUtils::resetLogFile();

    const auto labEngine = new A4Engine();
    labEngine->initialize();
    if (labEngine->getError() == CSCI441::OpenGLEngine::OPENGL_ENGINE_ERROR_NO_ERROR) {
        labEngine->run();
    }
    labEngine->shutdown();
    delete labEngine;

	return EXIT_SUCCESS;
}
