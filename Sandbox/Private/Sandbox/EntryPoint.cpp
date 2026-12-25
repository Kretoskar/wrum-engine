#include "PCH.h"
#include "Sandbox/Application/Application.h"
#include "Sandbox/AppPBDAVBD/ApplicationPBDAVBD.h"

int main(int argc, char* argv[])
{
    Sandbox::ApplicationPBDAVBD app;
    if (app.Init())
    {
        app.Run();
    }
}
