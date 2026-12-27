#include "games/klondike/KlondikeController.h"
#include "views/cli/CLIView.h"

int main()
{
    core::KlondikeController controller;
    cli::CLIView view(controller);
    view.run();
    return 0;
}