#include "ChessLayer.h"
#include "../MeshUtils.h"
#include "Clutch/Camera.h"
#include "Clutch/Scene.h"
#include "glm/gtc/matrix_transform.hpp"

namespace {

	using Mesh = std::pair<std::vector<Clutch::Vertex>, std::vector<uint32_t>>;

	constexpr float SQUARE = 0.5f;     // board square size
	constexpr int LATHE_SEGMENTS = 48; // smoothness around each piece

	// ------------------------------------------------------------------ materials
	// Wood colors get multiplied with a generated grain texture (values ~0.65-1.0), so they're a bit brighter
	const Clutch::Material lightWood{ .baseColor = { 0.98f, 0.74f, 0.47f }, .metallic = 0.0f, .roughness = 0.35f };
	const Clutch::Material darkWood{ .baseColor = { 0.40f, 0.22f, 0.11f }, .metallic = 0.0f, .roughness = 0.35f };
	const Clutch::Material frameWood{ .baseColor = { 0.20f, 0.10f, 0.05f }, .metallic = 0.0f, .roughness = 0.3f };
	const Clutch::Material tableWood{ .baseColor = { 0.12f, 0.07f, 0.04f }, .metallic = 0.0f, .roughness = 0.25f };
	const Clutch::Material wall{ .baseColor = { 0.16f, 0.17f, 0.21f }, .metallic = 0.0f, .roughness = 0.9f };
	const Clutch::Material floorMat{ .baseColor = { 0.10f, 0.08f, 0.07f }, .metallic = 0.0f, .roughness = 0.6f };

	// White = clear glass, black = smoky blue glass (baseColor tints light passing through)
	const Clutch::Material clearGlass{ .baseColor = { 0.98f, 0.97f, 0.95f }, .metallic = 0.0f, .roughness = 0.0f, .transmission = 1.0f, .ior = 1.5f };
	const Clutch::Material smokyGlass{ .baseColor = { 0.25f, 0.30f, 0.45f }, .metallic = 0.0f, .roughness = 0.0f, .transmission = 1.0f, .ior = 1.5f };

	// ------------------------------------------------------------------ wood grain texture
	// Grayscale grain made from value noise: long stripes running along U (the growth rings),
	// wobbled by noise so they're not straight, plus fine streaks. Multiplied by the material color.
	float hash(int x, int y, uint32_t seed)
	{
		uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return static_cast<float>((h ^ (h >> 16)) & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
	}

	// Smoothly interpolated random values on an integer grid that wraps every `period` cells, so the texture tiles
	float valueNoise(float x, float y, int periodX, int periodY, uint32_t seed)
	{
		int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
		float fx = x - x0, fy = y - y0;
		fx = fx * fx * (3.0f - 2.0f * fx);
		fy = fy * fy * (3.0f - 2.0f * fy);
		auto at = [&](int ix, int iy) { return hash(((ix % periodX) + periodX) % periodX, ((iy % periodY) + periodY) % periodY, seed); };
		float top = glm::mix(at(x0, y0), at(x0 + 1, y0), fx);
		float bottom = glm::mix(at(x0, y0 + 1), at(x0 + 1, y0 + 1), fx);
		return glm::mix(top, bottom, fy);
	}

	Clutch::VulkanTexture* makeWoodTexture(Clutch::Scene* scene, uint32_t seed)
	{
		constexpr uint32_t size = 256;
		std::vector<uint8_t> pixels(size * size * 4);
		for (uint32_t y = 0; y < size; y++)
		{
			for (uint32_t x = 0; x < size; x++)
			{
				float u = static_cast<float>(x) / size;
				float v = static_cast<float>(y) / size;

				// Rings: stripes across V, bent by low-frequency noise that changes slowly along the grain
				float warp = valueNoise(u * 3.0f, v * 4.0f, 3, 4, seed) * 2.0f + valueNoise(u * 6.0f, v * 8.0f, 6, 8, seed + 1) * 0.6f;
				float rings = 0.5f + 0.5f * std::sin((v * 9.0f + warp) * 6.2831853f);
				rings = std::pow(rings, 3.0f); // thin dark lines, wide light bands

				// Fine streaks running along the grain (stretched noise)
				float streaks = valueNoise(u * 4.0f, v * 96.0f, 4, 96, seed + 2);

				float tone = 0.97f - 0.20f * rings - 0.12f * streaks;
				size_t i = (static_cast<size_t>(y) * size + x) * 4;
				pixels[i + 0] = static_cast<uint8_t>(glm::clamp(tone, 0.0f, 1.0f) * 255.0f);
				pixels[i + 1] = static_cast<uint8_t>(glm::clamp(tone * 0.97f, 0.0f, 1.0f) * 255.0f);
				pixels[i + 2] = static_cast<uint8_t>(glm::clamp(tone * 0.93f, 0.0f, 1.0f) * 255.0f);
				pixels[i + 3] = 255;
			}
		}
		return scene->createTexture(size, size, std::move(pixels));
	}

	// ------------------------------------------------------------------ piece outlines
	// Profiles are (radius, height) from the bottom up. All share the same foot.
	std::vector<glm::vec2> baseProfile(float stemRadius)
	{
		return {
			{ 0.0f, 0.0f }, { 0.19f, 0.0f }, { 0.19f, 0.035f }, { 0.165f, 0.05f },
			{ 0.165f, 0.07f }, { 0.13f, 0.095f }, { stemRadius + 0.02f, 0.13f },
		};
	}

	Mesh lathe(const std::vector<glm::vec2>& profile)
	{
		Mesh mesh;
		MeshUtils::makeLathe(profile, LATHE_SEGMENTS, mesh.first, mesh.second);
		return mesh;
	}

	Mesh pawnMesh()
	{
		auto p = baseProfile(0.07f);
		p.insert(p.end(), { { 0.07f, 0.24f }, { 0.11f, 0.26f }, { 0.11f, 0.28f }, { 0.06f, 0.30f } });
		MeshUtils::appendArc(p, { 0.0f, 0.37f }, 0.085f, -45.0f, 90.0f, 10); // round head
		return lathe(p);
	}

	Mesh rookMesh()
	{
		auto p = baseProfile(0.10f);
		p.insert(p.end(), {
			{ 0.10f, 0.36f }, { 0.145f, 0.39f }, { 0.145f, 0.50f }, // flared tower top
			{ 0.105f, 0.50f }, { 0.105f, 0.46f }, { 0.0f, 0.46f },   // hollowed crown
		});
		return lathe(p);
	}

	Mesh bishopMesh()
	{
		auto p = baseProfile(0.07f);
		p.insert(p.end(), { { 0.075f, 0.30f }, { 0.12f, 0.325f }, { 0.12f, 0.345f }, { 0.07f, 0.36f } });
		// Mitre: swells out then tapers to a point
		p.insert(p.end(), { { 0.095f, 0.40f }, { 0.105f, 0.45f }, { 0.095f, 0.50f }, { 0.07f, 0.55f }, { 0.035f, 0.59f }, { 0.015f, 0.605f } });
		MeshUtils::appendArc(p, { 0.0f, 0.635f }, 0.03f, -60.0f, 90.0f, 6); // small ball on top
		return lathe(p);
	}

	Mesh queenMesh()
	{
		auto p = baseProfile(0.08f);
		p.insert(p.end(), { { 0.075f, 0.38f }, { 0.13f, 0.41f }, { 0.13f, 0.43f }, { 0.085f, 0.45f } });
		// Crown flares out, dips, then a dome
		p.insert(p.end(), { { 0.10f, 0.52f }, { 0.14f, 0.60f }, { 0.12f, 0.615f }, { 0.09f, 0.62f } });
		MeshUtils::appendArc(p, { 0.0f, 0.62f }, 0.09f, 0.0f, 70.0f, 5);
		MeshUtils::appendArc(p, { 0.0f, 0.735f }, 0.035f, -40.0f, 90.0f, 6); // ball on top
		return lathe(p);
	}

	Mesh cubeMesh()
	{
		Mesh mesh;
		MeshUtils::makeCube(mesh.first, mesh.second);
		return mesh;
	}

	// Copies `src` into `dst` with a transform applied, so a piece made of several parts is still
	// one object (drags, selects and refracts as a whole).
	void appendTransformed(Mesh& dst, const Mesh& src, const glm::mat4& transform)
	{
		glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(transform)));
		uint32_t offset = static_cast<uint32_t>(dst.first.size());
		for (Clutch::Vertex v : src.first)
		{
			v.position = glm::vec3(transform * glm::vec4(v.position, 1.0f));
			v.normal = glm::normalize(normalMatrix * v.normal);
			dst.first.push_back(v);
		}
		for (uint32_t index : src.second)
			dst.second.push_back(index + offset);
	}

	glm::mat4 boxTransform(glm::vec3 center, glm::vec3 size)
	{
		return glm::scale(glm::translate(glm::mat4(1.0f), center), size);
	}

	Mesh kingMesh()
	{
		auto p = baseProfile(0.085f);
		p.insert(p.end(), { { 0.08f, 0.42f }, { 0.135f, 0.45f }, { 0.135f, 0.47f }, { 0.09f, 0.49f } });
		p.insert(p.end(), { { 0.11f, 0.58f }, { 0.13f, 0.66f }, { 0.08f, 0.70f }, { 0.0f, 0.70f } });
		Mesh king = lathe(p);
		// Cross on top: an upright bar and a crossbar
		Mesh cube = cubeMesh();
		appendTransformed(king, cube, boxTransform({ 0.0f, 0.77f, 0.0f }, { 0.04f, 0.15f, 0.04f }));
		appendTransformed(king, cube, boxTransform({ 0.0f, 0.79f, 0.0f }, { 0.12f, 0.04f, 0.04f }));
		return king;
	}

	Mesh knightMesh()
	{
		// Stylized horse: turned base, a neck leaning forward, and a head pointing forward (-z)
		auto p = baseProfile(0.12f);
		p.insert(p.end(), { { 0.14f, 0.16f }, { 0.14f, 0.19f }, { 0.0f, 0.19f } });
		Mesh knight = lathe(p);
		Mesh cube = cubeMesh();

		glm::mat4 neck = glm::translate(glm::mat4(1.0f), { 0.0f, 0.33f, 0.02f });
		neck = glm::rotate(neck, glm::radians(-18.0f), glm::vec3(1, 0, 0));
		appendTransformed(knight, cube, glm::scale(neck, { 0.13f, 0.30f, 0.17f }));

		glm::mat4 head = glm::translate(glm::mat4(1.0f), { 0.0f, 0.49f, -0.06f });
		head = glm::rotate(head, glm::radians(25.0f), glm::vec3(1, 0, 0));
		appendTransformed(knight, cube, glm::scale(head, { 0.12f, 0.12f, 0.26f }));
		return knight;
	}

	enum class Piece { Pawn, Rook, Knight, Bishop, Queen, King };

	struct PieceMeshes
	{
		Mesh pawn, rook, knight, bishop, queen, king, cube;
	};

	// Board square (file 0-7 = a-h, rank 0-7 = 1-8) to world position on the board surface.
	// White sits at +z, closest to the camera.
	glm::vec3 squarePosition(int file, int rank)
	{
		return glm::vec3((file - 3.5f) * SQUARE, 0.0f, (3.5f - rank) * SQUARE);
	}

	// Pieces float 3 mm above the board. If a glass piece's flat bottom sat exactly on the board's
	// top face, rays leaving through the bottom would start inside the board and render dark speckles.
	constexpr float PIECE_LIFT = 0.003f;

	Clutch::SceneObject* addMesh(Clutch::Scene* scene, const Mesh& mesh, const glm::mat4& transform, const Clutch::Material& material,
		bool pickable = true, Clutch::VulkanTexture* texture = nullptr)
	{
		Clutch::SceneObject* object = scene->addSceneObject(mesh.first, mesh.second, transform, texture);
		object->setMaterial(material);
		object->setPickable(pickable);
		return object;
	}

	void addPiece(Clutch::Scene* scene, const PieceMeshes& meshes, Piece piece, int file, int rank, bool white)
	{
		const Clutch::Material& glass = white ? clearGlass : smokyGlass;
		// Pieces face the opponent: white looks toward -z, black is turned around
		glm::mat4 base = glm::translate(glm::mat4(1.0f), squarePosition(file, rank) + glm::vec3(0.0f, PIECE_LIFT, 0.0f));
		if (!white)
			base = glm::rotate(base, glm::radians(180.0f), glm::vec3(0, 1, 0));

		const Mesh* mesh = nullptr;
		switch (piece)
		{
		case Piece::Pawn:   mesh = &meshes.pawn; break;
		case Piece::Rook:   mesh = &meshes.rook; break;
		case Piece::Knight: mesh = &meshes.knight; break;
		case Piece::Bishop: mesh = &meshes.bishop; break;
		case Piece::Queen:  mesh = &meshes.queen; break;
		case Piece::King:   mesh = &meshes.king; break;
		}
		addMesh(scene, *mesh, base, glass);
	}

}

void ChessLayer::OnAttach()
{
	Clutch::Window& window = Clutch::Application::Get().GetWindow();
	Clutch::Scene* scene = window.GetScene();
	window.SetGridVisible(false);
	// Glass edges and refractions need real supersampling to look clean
	scene->setAntiAliasing(Clutch::AntiAliasing::SSAA2x);

	// Dark night sky (only seen through the open sides of the room and in reflections)
	scene->setSkyColors(glm::vec3(0.03f, 0.03f, 0.05f), glm::vec3(0.01f, 0.01f, 0.02f));
	scene->setStarIntensity(0.0f);

	// Camera low over white's side, looking across the board like a product shot
	Clutch::Camera* camera = window.GetCamera();
	glm::vec3 eye(2.6f, 1.25f, 3.4f);
	glm::vec3 target(-0.2f, 0.25f, 0.0f);
	glm::vec3 forward = glm::normalize(target - eye);
	camera->setPosition(eye);
	camera->setYaw(glm::degrees(atan2(forward.z, forward.x)));
	camera->setPitch(glm::degrees(asin(forward.y)));

	// Lighting (max 4 lights): warm key, cool blue rim from behind, magenta accent, dim fill
	scene->addPointLight(glm::vec3(-2.2f, 2.6f, 2.2f), glm::vec3(1.7f, 1.15f, 0.7f));  // warm key, front left
	scene->addPointLight(glm::vec3(2.4f, 1.6f, -2.8f), glm::vec3(0.4f, 0.75f, 1.8f));  // cool rim, back right
	scene->addPointLight(glm::vec3(-3.0f, 0.9f, -2.2f), glm::vec3(1.1f, 0.25f, 0.8f)); // magenta accent, back left
	scene->addPointLight(glm::vec3(3.5f, 2.2f, 3.0f), glm::vec3(0.25f, 0.28f, 0.35f)); // soft fill near camera

	PieceMeshes meshes{ pawnMesh(), rookMesh(), knightMesh(), bishopMesh(), queenMesh(), kingMesh(), cubeMesh() };

	// ------------------------------------------------------------------ room + table
	const Mesh& cube = meshes.cube;
	addMesh(scene, cube, boxTransform({ 0.0f, -2.1f, 0.0f }, { 20.0f, 0.2f, 20.0f }), floorMat, false);   // floor
	addMesh(scene, cube, boxTransform({ 0.0f, 1.0f, -6.0f }, { 20.0f, 6.4f, 0.2f }), wall, false);       // back wall
	addMesh(scene, cube, boxTransform({ -6.0f, 1.0f, 0.0f }, { 0.2f, 6.4f, 20.0f }), wall, false);       // left wall
	Clutch::VulkanTexture* woodA = makeWoodTexture(scene, 11);
	Clutch::VulkanTexture* woodB = makeWoodTexture(scene, 29);
	addMesh(scene, cube, boxTransform({ 0.0f, -1.03f, 0.0f }, { 7.0f, 1.94f, 5.5f }), tableWood, false, woodB); // table

	// ------------------------------------------------------------------ board
	// Raised frame, then 64 squares on top. h1 (file 7, rank 0) is a light square.
	addMesh(scene, cube, boxTransform({ 0.0f, -0.06f, 0.0f }, { 8 * SQUARE + 0.35f, 0.1f, 8 * SQUARE + 0.35f }), frameWood, false, woodA);
	for (int file = 0; file < 8; file++)
	{
		for (int rank = 0; rank < 8; rank++)
		{
			bool light = (file + rank) % 2 == 1;
			glm::vec3 center = squarePosition(file, rank) + glm::vec3(0.0f, -0.04f, 0.0f);
			// Like a real board, the grain alternates direction: dark squares are turned 90 degrees
			glm::mat4 square = glm::translate(glm::mat4(1.0f), center);
			if (!light)
				square = glm::rotate(square, glm::radians(90.0f), glm::vec3(0, 1, 0));
			square = glm::scale(square, { SQUARE, 0.08f, SQUARE });
			addMesh(scene, cube, square, light ? lightWood : darkWood, false, light ? woodA : woodB);
		}
	}

	// ------------------------------------------------------------------ pieces
	const Piece backRank[8] = { Piece::Rook, Piece::Knight, Piece::Bishop, Piece::Queen, Piece::King, Piece::Bishop, Piece::Knight, Piece::Rook };
	for (int file = 0; file < 8; file++)
	{
		// 1. e4 e5 2. Nf3: e-pawns moved up two, g1 knight on f3
		int whitePawnRank = (file == 4) ? 3 : 1;
		int blackPawnRank = (file == 4) ? 4 : 6;
		addPiece(scene, meshes, Piece::Pawn, file, whitePawnRank, true);
		addPiece(scene, meshes, Piece::Pawn, file, blackPawnRank, false);

		if (file == 6)
			addPiece(scene, meshes, Piece::Knight, 5, 2, true); // Nf3
		else
			addPiece(scene, meshes, backRank[file], file, 0, true);
		addPiece(scene, meshes, backRank[file], file, 7, false);
	}
}
