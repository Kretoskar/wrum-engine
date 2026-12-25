#include "PCH.h"
#include "Sandbox/Application/Application.h"

int main(int argc, char* argv[])
{
    Sandbox::Application app;
    if (app.Init())
    {
        app.Run();
    }
}