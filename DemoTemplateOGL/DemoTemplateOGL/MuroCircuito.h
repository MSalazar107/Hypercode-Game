#ifndef MUROCIRCUITO_H
#define MUROCIRCUITO_H
// MuroCircuito: muro de circuitos
#include <vector>
#include <string.h>
#include "Base/Utilities.h"
#include "Base/model.h"
#include "Base/mesh.h"

class MuroCircuito : public Model {
private:
	// agregar cara
	static void cara(std::vector<Vertex>& v, std::vector<unsigned int>& idx,
		glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n, float uMax, float vMax) {
		unsigned int base = (unsigned int)v.size();
		glm::vec3 blanco(1.0f);
		v.emplace_back(p0, glm::vec2(0.0f, 0.0f), n, blanco);
		v.emplace_back(p1, glm::vec2(uMax, 0.0f), n, blanco);
		v.emplace_back(p2, glm::vec2(uMax, vMax), n, blanco);
		v.emplace_back(p3, glm::vec2(0.0f, vMax), n, blanco);
		bool ccw = glm::dot(glm::cross(p1 - p0, p2 - p0), n) > 0.0f;
		if (ccw) {
			idx.push_back(base); idx.push_back(base + 1); idx.push_back(base + 2);
			idx.push_back(base); idx.push_back(base + 2); idx.push_back(base + 3);
		} else {
			idx.push_back(base); idx.push_back(base + 2); idx.push_back(base + 1);
			idx.push_back(base); idx.push_back(base + 3); idx.push_back(base + 2);
		}
	}
public:
	// agregar caja
	MuroCircuito(Camera* cam, const char* archivoTextura, float cx, float cy, float cz,
		float hx, float hy, float hz, float tile = 16.0f) {
		cameraDetails = cam;
		name = "MuroCircuito";
		float x0 = cx - hx, x1 = cx + hx;
		float y0 = cy - hy, y1 = cy + hy;
		float z0 = cz - hz, z1 = cz + hz;
		float ux = (hx * 2.0f) / tile, uy = (hy * 2.0f) / tile, uz = (hz * 2.0f) / tile;
		std::vector<Vertex> v;
		std::vector<unsigned int> idx;
		v.reserve(20);
		idx.reserve(30);
		cara(v, idx, glm::vec3(x1, y0, z1), glm::vec3(x1, y0, z0), glm::vec3(x1, y1, z0), glm::vec3(x1, y1, z1), glm::vec3(1, 0, 0), uz, uy);
		cara(v, idx, glm::vec3(x0, y0, z0), glm::vec3(x0, y0, z1), glm::vec3(x0, y1, z1), glm::vec3(x0, y1, z0), glm::vec3(-1, 0, 0), uz, uy);
		cara(v, idx, glm::vec3(x0, y0, z1), glm::vec3(x1, y0, z1), glm::vec3(x1, y1, z1), glm::vec3(x0, y1, z1), glm::vec3(0, 0, 1), ux, uy);
		cara(v, idx, glm::vec3(x1, y0, z0), glm::vec3(x0, y0, z0), glm::vec3(x0, y1, z0), glm::vec3(x1, y1, z0), glm::vec3(0, 0, -1), ux, uy);
		cara(v, idx, glm::vec3(x0, y1, z1), glm::vec3(x1, y1, z1), glm::vec3(x1, y1, z0), glm::vec3(x0, y1, z0), glm::vec3(0, 1, 0), ux, uz);
		cara(v, idx, glm::vec3(x0, y0, z0), glm::vec3(x1, y0, z0), glm::vec3(x1, y0, z1), glm::vec3(x0, y0, z1), glm::vec3(0, -1, 0), ux, uz);

		Texture t;
		TextureFromFile(t, archivoTextura, this->directory);
#ifdef _WIN32
		strcpy_s(t.type, 255, "texture_diffuse");
		strcpy_s(t.path, 1024, archivoTextura);
#else
		strcpy(t.type, "texture_diffuse");
		strcpy(t.path, archivoTextura);
#endif
		std::vector<Texture> textures;
		std::vector<Material> materials;
		textures.emplace_back(t);
		meshes.emplace_back(Mesh::createMesh(v, idx, textures, materials));
		textures_loaded.emplace_back(&this->meshes[0]->textures.data()[0]);
		setDefaultShader(false);
	}
	virtual ~MuroCircuito() {}
};

#endif
