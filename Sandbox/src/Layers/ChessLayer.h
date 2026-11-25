#pragma once
#include "Clutch.h"

// Glass chess set on a wooden board, in a dark room with moody colored lighting.
// Pieces are built in code by spinning 2D outlines (MeshUtils::makeLathe). The position is
// the opening 1. e4 e5 2. Nf3 so it looks like a game in progress.
// Pieces can be clicked and dragged with the editor; the board, table and room can't.
class ChessLayer : public Clutch::Layer
{
public:
	void OnAttach() override;
};
