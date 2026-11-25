#pragma once
#include <vector>
#include <cmath>
#include "glm/glm.hpp"
#include "Clutch/Vertex.h"

// Small procedural mesh builders for demo scenes.
namespace MeshUtils {

	// Unit cube centered on the origin (-0.5..0.5). 4 vertices per face so each face gets a flat normal.
	inline void makeCube(std::vector<Clutch::Vertex>& vertices, std::vector<uint32_t>& indices)
	{
		const glm::vec3 normals[6] = {
			{ 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
		};

		for (const glm::vec3& n : normals)
		{
			// Two axes perpendicular to the normal span the face
			glm::vec3 u = (n.y != 0.0f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
			glm::vec3 v = glm::cross(n, u);

			uint32_t base = static_cast<uint32_t>(vertices.size());
			const glm::vec2 corners[4] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
			for (const glm::vec2& c : corners)
			{
				glm::vec3 pos = 0.5f * (n + c.x * u + c.y * v);
				vertices.push_back({ pos, n, glm::vec3(1.0f), (c + 1.0f) * 0.5f });
			}
			indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
		}
	}

	// Lathe / surface of revolution: spins a 2D profile around the Y axis, like a wood-turned
	// chess piece. Each profile point is (radius, height), listed bottom to top. Start and end the
	// profile at radius 0 so the mesh is closed (glass refraction needs a closed surface).
	// Corners sharper than `creaseDegrees` get a hard edge, gentler bends are smoothed.
	inline void makeLathe(const std::vector<glm::vec2>& profile, int segments,
		std::vector<Clutch::Vertex>& vertices, std::vector<uint32_t>& indices, float creaseDegrees = 40.0f)
	{
		const size_t count = profile.size();
		if (count < 2)
			return;

		// Outward normal of each profile segment, in (radius, height) space.
		// Going up the profile (+height) the outward side is +radius, so rotate the tangent clockwise.
		std::vector<glm::vec2> segmentNormals(count - 1);
		for (size_t i = 0; i + 1 < count; i++)
		{
			glm::vec2 tangent = profile[i + 1] - profile[i];
			glm::vec2 n(tangent.y, -tangent.x);
			float len = glm::length(n);
			segmentNormals[i] = len > 0.0f ? n / len : glm::vec2(1.0f, 0.0f);
		}

		// Normal at each end of each segment: averaged with the neighbour unless the bend is a crease
		const float creaseCos = std::cos(glm::radians(creaseDegrees));
		auto normalAt = [&](size_t point, size_t segment) -> glm::vec2
		{
			glm::vec2 own = segmentNormals[segment];
			size_t neighbour = (point == segment) ? segment - 1 : segment + 1; // segment before / after this point
			bool hasNeighbour = (point == segment) ? (segment > 0) : (segment + 1 < segmentNormals.size());
			if (!hasNeighbour)
				return own;
			glm::vec2 other = segmentNormals[neighbour];
			if (glm::dot(own, other) < creaseCos)
				return own;
			return glm::normalize(own + other);
		};

		const float height = std::max(profile.back().y - profile.front().y, 1e-4f);
		const float twoPi = 6.28318530718f;

		// Each profile segment becomes its own band of (segments + 1) x 2 vertices. Duplicating the
		// rings per band is what lets creases have two different normals at the same position.
		for (size_t s = 0; s + 1 < count; s++)
		{
			uint32_t bandStart = static_cast<uint32_t>(vertices.size());
			for (int end = 0; end < 2; end++)
			{
				size_t p = s + end;
				glm::vec2 point = profile[p];
				glm::vec2 n2 = normalAt(p, s);
				for (int k = 0; k <= segments; k++)
				{
					float angle = twoPi * static_cast<float>(k) / static_cast<float>(segments);
					float c = std::cos(angle), sn = std::sin(angle);
					glm::vec3 position(point.x * c, point.y, point.x * sn);
					glm::vec3 normal = glm::normalize(glm::vec3(n2.x * c, n2.y, n2.x * sn));
					glm::vec2 uv(static_cast<float>(k) / segments, (point.y - profile.front().y) / height);
					vertices.push_back({ position, normal, glm::vec3(1.0f), uv });
				}
			}

			uint32_t ring = static_cast<uint32_t>(segments + 1);
			for (int k = 0; k < segments; k++)
			{
				uint32_t a = bandStart + k, b = a + 1;
				uint32_t c = a + ring, d = c + 1;
				indices.insert(indices.end(), { a, c, b, b, c, d });
			}
		}
	}

	// Appends points along a circular arc (center in profile space), from startDeg to endDeg.
	// Angle 0 = +radius, 90 = straight up. Handy for rounded heads and collars.
	inline void appendArc(std::vector<glm::vec2>& profile, glm::vec2 center, float radius,
		float startDeg, float endDeg, int steps)
	{
		for (int i = 0; i <= steps; i++)
		{
			float a = glm::radians(startDeg + (endDeg - startDeg) * static_cast<float>(i) / steps);
			profile.push_back(center + radius * glm::vec2(std::cos(a), std::sin(a)));
		}
	}

}
