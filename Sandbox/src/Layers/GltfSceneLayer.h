#pragma once
#include "Clutch.h"
#include <string>

// Loads a glTF scene exported from Blender (or any other 3D tool).
// In Blender: File > Export > glTF 2.0, format "glTF Binary (.glb)", and tick
// "Include > Punctual Lights" and "Cameras" if you want those too. Put the .glb in assets/scenes/.
class GltfSceneLayer : public Clutch::Layer
{
public:
	explicit GltfSceneLayer(std::string filePath) : Layer("glTF Scene"), m_FilePath(std::move(filePath)) {}

	void OnAttach() override;

private:
	std::string m_FilePath;
};
