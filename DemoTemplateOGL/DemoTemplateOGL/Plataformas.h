#ifndef PLATAFORMAS_H
#define PLATAFORMAS_H
// Plataformas: escalera al cielo
#include <vector>
#include <cmath>
#include "Base/model.h"
#include "Terreno.h"

class Soporte {
private:
	float minX, minZ, maxX, maxZ;
	float top;
	bool activo;
public:
	Soporte(float x0, float z0, float x1, float z1, float altura, bool act)
		: minX(x0), minZ(z0), maxX(x1), maxZ(z1), top(altura), activo(act) {}
	// Get/Set
	float getMinX() const { return minX; }
	float getMinZ() const { return minZ; }
	float getMaxX() const { return maxX; }
	float getMaxZ() const { return maxZ; }
	float getTop() const { return top; }
	bool estaActivo() const { return activo; }
	void setActivo(bool v) { activo = v; }
	// punto dentro del soporte
	bool contiene(float x, float z) const { return x >= minX && x <= maxX && z >= minZ && z <= maxZ; }
};

static const float PLT_ESCALA = 1.5f;
static const float PLT_MEDIO_X = 3.96f * PLT_ESCALA;
static const float PLT_MEDIO_Z = 3.43f * PLT_ESCALA;
static const float PLT_TOPE_LOCAL = 0.14f * PLT_ESCALA;
static const float PLT_SALTO = 4.5f;
static const float PLT_SEPARACION = 7.0f;
static const float PLT_RETRASO = 0.55f;
static const float PLT_APARICION = 0.6f;

class Plataformas {
private:
	struct Peldano {
		Model* visual;
		glm::vec3 centro;
		glm::vec3 escala;
	};
	std::vector<Peldano> pasos;
	std::vector<Soporte> soportes;
	bool iniciada = false;
	float reloj = 0.0f;

public:
	// crear escalera
	Plataformas(Camera* cam, Terreno* ter, std::vector<Model*>& escena, float x, float zTope, float alturaTope) {
		std::vector<glm::vec3> centros;
		for (int j = 0; j < 20; j++) {
			float top = alturaTope - PLT_SALTO * j;
			float z = zTope + PLT_SEPARACION * j;
			centros.push_back(glm::vec3(x, top, z));
			if (top - ter->Superficie(x, z) <= 3.5f || z > 140.0f)
				break;
		}
		for (int k = (int)centros.size() - 1; k >= 0; k--) {
			Peldano p;
			p.centro = centros[k];
			// descanso superior
			float ancho = (k == 0) ? PLT_ESCALA * 2.2f : PLT_ESCALA;
			p.escala = glm::vec3(ancho, PLT_ESCALA, PLT_ESCALA);
			p.visual = new Model("models/platform/platform.glb", cam);
			Model* solido = (Model*)p.visual->getModelAttributes()->at(0).hitbox;
			if (solido != NULL) {
				delete solido;
				p.visual->getModelAttributes()->at(0).hitbox = NULL;
			}
			p.visual->ignoreAABB = true;
			p.visual->walkeable = false;
			p.visual->setActive(false);
			glm::vec3 pos(p.centro.x, p.centro.y - PLT_TOPE_LOCAL, p.centro.z);
			glm::vec3 esc(0.02f, 0.02f, 0.02f);
			p.visual->setTranslate(&pos);
			p.visual->setNextTranslate(&pos);
			p.visual->setScale(&esc);
			escena.emplace_back(p.visual);
			float hx = PLT_MEDIO_X * (ancho / PLT_ESCALA) * 0.92f;
			float hz = PLT_MEDIO_Z * 0.92f;
			soportes.push_back(Soporte(p.centro.x - hx, p.centro.z - hz, p.centro.x + hx, p.centro.z + hz, p.centro.y, false));
			pasos.push_back(p);
		}
	}

	// activar peldanos
	void iniciar() {
		iniciada = true;
		reloj = 0.0f;
	}
	bool haIniciado() const { return iniciada; }
	int getCantidad() const { return (int)pasos.size(); }
	const std::vector<Soporte>& getSoportes() const { return soportes; }

	void actualizar(float dt) {
		if (!iniciada)
			return;
		reloj += dt;
		for (size_t k = 0; k < pasos.size(); k++) {
			float t = (reloj - (float)k * PLT_RETRASO) / PLT_APARICION;
			if (t <= 0.0f)
				continue;
			if (t > 1.0f)
				t = 1.0f;
			float e = 1.0f - (1.0f - t) * (1.0f - t);
			if (e < 0.02f) e = 0.02f;
			Peldano& p = pasos[k];
			p.visual->setActive(true);
			glm::vec3 esc = p.escala * e;
			glm::vec3 pos(p.centro.x, p.centro.y - PLT_TOPE_LOCAL * e, p.centro.z);
			p.visual->setScale(&esc);
			p.visual->setTranslate(&pos);
			p.visual->setNextTranslate(&pos);
			soportes[k].setActivo(t >= 1.0f);
		}
	}
};

#endif
