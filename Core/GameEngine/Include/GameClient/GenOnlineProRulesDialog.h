#pragma once

class GameWindow;
class GenOnlineLobbyInterface;

namespace GenOnlineProRules
{
void open();
void refresh(GameWindow* button, GenOnlineLobbyInterface& lobby);
void close();
}
