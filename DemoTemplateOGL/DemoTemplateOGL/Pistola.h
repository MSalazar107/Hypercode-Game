#ifndef PISTOLA_H
#define PISTOLA_H
// Pistola de Dash
#include <vector>
#include <string.h>
#include <cmath>
#include "Base/Utilities.h"
#include "Base/model.h"
#include "Base/mesh.h"

// posicion del arma
static const glm::vec3 PIS_OFFSET_CAMARA(0.95f, -0.80f, -2.40f);
// posicion en camara orbital
static const glm::vec3 PIS_PIVOTE_ORBITAL(0.0f, 3.0f, 0.0f);
static const glm::vec3 PIS_OFFSET_ORBITAL(0.9f, -0.3f, -1.2f);

// caja de color
struct PisParte {
	const char* textura;
	float cx, cy, cz, hx, hy, hz;
};

// modelo de cajas
class ModeloCajas : public Model {
private:
	static void cara(std::vector<Vertex>& v, std::vector<unsigned int>& idx,
		glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 n) {
		unsigned int base = (unsigned int)v.size();
		glm::vec3 blanco(1.0f);
		v.emplace_back(p0, glm::vec2(0.0f, 0.0f), n, blanco);
		v.emplace_back(p1, glm::vec2(1.0f, 0.0f), n, blanco);
		v.emplace_back(p2, glm::vec2(1.0f, 1.0f), n, blanco);
		v.emplace_back(p3, glm::vec2(0.0f, 1.0f), n, blanco);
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
	ModeloCajas(Camera* cam, const std::vector<PisParte>& partes) {
		cameraDetails = cam;
		name = "ModeloCajas";
		for (size_t k = 0; k < partes.size(); k++) {
			const PisParte& p = partes[k];
			float x0 = p.cx - p.hx, x1 = p.cx + p.hx;
			float y0 = p.cy - p.hy, y1 = p.cy + p.hy;
			float z0 = p.cz - p.hz, z1 = p.cz + p.hz;
			std::vector<Vertex> v;
			std::vector<unsigned int> idx;
			cara(v, idx, glm::vec3(x1, y0, z1), glm::vec3(x1, y0, z0), glm::vec3(x1, y1, z0), glm::vec3(x1, y1, z1), glm::vec3(1, 0, 0));
			cara(v, idx, glm::vec3(x0, y0, z0), glm::vec3(x0, y0, z1), glm::vec3(x0, y1, z1), glm::vec3(x0, y1, z0), glm::vec3(-1, 0, 0));
			cara(v, idx, glm::vec3(x0, y0, z1), glm::vec3(x1, y0, z1), glm::vec3(x1, y1, z1), glm::vec3(x0, y1, z1), glm::vec3(0, 0, 1));
			cara(v, idx, glm::vec3(x1, y0, z0), glm::vec3(x0, y0, z0), glm::vec3(x0, y1, z0), glm::vec3(x1, y1, z0), glm::vec3(0, 0, -1));
			cara(v, idx, glm::vec3(x0, y1, z1), glm::vec3(x1, y1, z1), glm::vec3(x1, y1, z0), glm::vec3(x0, y1, z0), glm::vec3(0, 1, 0));
			cara(v, idx, glm::vec3(x0, y0, z0), glm::vec3(x1, y0, z0), glm::vec3(x1, y0, z1), glm::vec3(x0, y0, z1), glm::vec3(0, -1, 0));

			Texture t;
			TextureFromFile(t, p.textura, this->directory);
#ifdef _WIN32
			strcpy_s(t.type, 255, "texture_diffuse");
			strcpy_s(t.path, 1024, p.textura);
#else
			strcpy(t.type, "texture_diffuse");
			strcpy(t.path, p.textura);
#endif
			std::vector<Texture> textures;
			std::vector<Material> materials;
			textures.emplace_back(t);
			meshes.emplace_back(Mesh::createMesh(v, idx, textures, materials));
			textures_loaded.emplace_back(&this->meshes[k]->textures.data()[0]);
		}
		setDefaultShader(false);
	}
	virtual ~ModeloCajas() {}
};

class Pistola {
private:
	Model* cuerpo = NULL;
	ModeloCajas* destello = NULL;
	ModeloCajas* rayo = NULL;
	glm::vec3 destinoRayo = glm::vec3(0.0f);
	float tRayo = 0.0f;
	float retroceso = 0.0f;
	float tDestello = 0.0f;

	// colocar con rotacion
	static void colocar(Model* m, const glm::vec3& p, const glm::mat4& R) {
		float r02 = R[2][0], r12 = R[2][1], r22 = R[2][2], r01 = R[1][0], r00 = R[0][0];
		float r10 = R[0][1], r11 = R[1][1];
		float a, b, c;
		if (fabsf(r02) > 0.9999f) {
			b = r02 > 0.0f ? 1.5707963f : -1.5707963f;
			a = 0.0f;
			c = atan2f(r10, r11);
		} else {
			b = asinf(r02);
			a = atan2f(-r12, r22);
			c = atan2f(-r01, r00);
		}
		glm::vec3 pos = p;
		m->setTranslate(&pos);
		m->setRotX(glm::degrees(a));
		m->setRotY(glm::degrees(b));
		m->setRotZ(glm::degrees(c));
	}

public:
	Pistola(Camera* cam) {
		// modelo de la pistola
		cuerpo = new Model("models/pistola/pistola.glb", cam);
		std::vector<PisParte> flash = {
			{ "billboards/hack_blanco.png", 0.0f, 0.0f, 0.0f, 0.10f, 0.10f, 0.10f },
			{ "billboards/hack_cyan.png",   0.0f, 0.0f, 0.0f, 0.05f, 0.05f, 0.30f }
		};
		destello = new ModeloCajas(cam, flash);
		std::vector<PisParte> traza = {
			{ "billboards/hack_cyan.png", 0.0f, 0.0f, -0.5f, 0.05f, 0.05f, 0.5f }
		};
		rayo = new ModeloCajas(cam, traza);
	}
	~Pistola() {
		delete cuerpo;
		delete destello;
		delete rayo;
	}

	// disparar
	void disparo(const glm::vec3& destino) {
		retroceso = 1.0f;
		tDestello = 0.06f;
		destinoRayo = destino;
		tRayo = 0.10f;
	}
	void actualizar(float dt) {
		if (retroceso > 0.0f) {
			retroceso -= dt * 7.0f;
			if (retroceso < 0.0f) retroceso = 0.0f;
		}
		if (tDestello > 0.0f) tDestello -= dt;
		if (tRayo > 0.0f) tRayo -= dt;
	}

	// dibujar pistola
	void dibujar(Camera* cam, const glm::vec3& jugador, bool orbital, float progresoRecarga) {
		float yaw = glm::radians(cam->getYaw());
		float pitch = glm::radians(cam->getPitch());
		// camara a mundo
		glm::mat4 C = glm::rotate(glm::mat4(1.0f), -yaw, glm::vec3(0, 1, 0)) * glm::rotate(glm::mat4(1.0f), -pitch, glm::vec3(1, 0, 0));

		float bajada = 0.0f, giro = 0.0f;
		if (progresoRecarga > 0.0f) {
			float s = sinf(progresoRecarga * 3.14159265f);
			bajada = 0.55f * s;
			giro = -35.0f * s;
		}
		// retroceso
		glm::vec3 offLocal;
		glm::vec3 base;
		if (orbital) {
			base = jugador + PIS_PIVOTE_ORBITAL;
			offLocal = PIS_OFFSET_ORBITAL;
		} else {
			base = cam->getPosition();
			offLocal = PIS_OFFSET_CAMARA;
		}
		offLocal += glm::vec3(0.0f, -bajada + 0.04f * retroceso, 0.30f * retroceso);
		glm::vec4 w = C * glm::vec4(offLocal.x, offLocal.y, offLocal.z, 0.0f);
		glm::vec3 pos = base + glm::vec3(w.x, w.y, w.z);
		glm::mat4 R = C * glm::rotate(glm::mat4(1.0f), glm::radians(giro + 7.0f * retroceso), glm::vec3(1, 0, 0));

		if (!orbital)
			glClear(GL_DEPTH_BUFFER_BIT);
		colocar(cuerpo, pos, R);
		cuerpo->Draw();
		if (tDestello > 0.0f) {
			glm::vec4 boca = R * glm::vec4(0.0f, 0.19f, -1.85f, 0.0f);
			colocar(destello, pos + glm::vec3(boca.x, boca.y, boca.z), R);
			destello->Draw();
		}
		// trazador
		if (tRayo > 0.0f) {
			glm::vec4 b = R * glm::vec4(0.0f, 0.19f, -1.7f, 0.0f);
			glm::vec3 inicio = pos + glm::vec3(b.x, b.y, b.z);
			glm::vec3 dir = destinoRayo - inicio;
			float largo = glm::length(dir);
			if (largo > 0.5f) {
				glm::vec3 f = dir / largo;
				glm::vec3 arriba = fabsf(f.y) > 0.99f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
				glm::vec3 r = glm::normalize(glm::cross(f, arriba));
				glm::vec3 u = glm::cross(r, f);
				glm::mat4 B(1.0f);
				B[0] = glm::vec4(r.x, r.y, r.z, 0.0f);
				B[1] = glm::vec4(u.x, u.y, u.z, 0.0f);
				B[2] = glm::vec4(-f.x, -f.y, -f.z, 0.0f);
				glm::vec3 esc(1.0f, 1.0f, largo);
				rayo->setScale(&esc);
				colocar(rayo, inicio, B);
				rayo->Draw();
			}
		}
	}
};

#endif
