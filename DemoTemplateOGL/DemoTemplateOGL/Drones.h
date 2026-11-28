#ifndef DRONES_H
#define DRONES_H
// Drones: enjambre de la lluvia
#include <vector>
#include <cmath>
#include <cstdlib>
#include "Base/model.h"
#include "Base/Billboard.h"
#include "Terreno.h"
#include "Combate.h"

static const int   DRON_CANTIDAD = 4;
static const int   DRON_VIDA = 1;
static const int   DRON_DANO = 5;
static const float DRON_ESCALA = 0.25f;
static const glm::vec3 DRON_CENTRO_LOCAL(13.75f, 5.89f, -4.19f);
static const float DRON_ROT_OFFSET = 0.0f;
static const float DRON_RADIO_IMPACTO = 3.0f;
static const float DRON_VEL_BALA = 38.0f;
static const float DRON_ALCANCE = 110.0f;
static const float DRON_REAPARICION = 8.0f;

class Drones : public ObjetivoAereo {
private:
	// datos internos
	struct Dron {
		Model* modelo = NULL;
		glm::vec3 pos = glm::vec3(0.0f);
		float ang = 0.0f;
		float vel = 0.6f;
		float radio = 28.0f;
		float altura = 16.0f;
		float fase = 0.0f;
		float tDisparo = 2.0f;
		float tReaparicion = 0.0f;
		int hp = DRON_VIDA;
		bool vivo = false;
	};

	struct Proyectil {
		glm::vec3 pos, vel;
		float vida;
	};

	Camera* cam;
	Combate* combate;
	Terreno* ter;
	std::vector<Dron> drones;
	std::vector<Proyectil> proyectiles;
	Billboard* bala = NULL;
	bool activo = false;
	float tRetirada = 0.0f;
	float reloj = 0.0f;

	static float azar() { return (float)rand() / (float)RAND_MAX; }

	// colocar modelo
	void aplicar(Dron& d, float giro) {
		glm::vec3 off = DRON_CENTRO_LOCAL * DRON_ESCALA;
		float a = glm::radians(giro);
		float c = cosf(a), s = sinf(a);
		glm::vec3 offGirado(off.x * c + off.z * s, off.y, -off.x * s + off.z * c);
		glm::vec3 p = d.pos - offGirado;
		d.modelo->setTranslate(&p);
		d.modelo->setNextTranslate(&p);
		d.modelo->setRotY(giro);
		d.modelo->setNextRotY(giro);
	}
	// reubicar en el cielo
	void aparecer(Dron& d, const glm::vec3& jp) {
		d.ang = azar() * 6.2831853f;
		d.vel = (0.45f + azar() * 0.35f) * (azar() < 0.5f ? 1.0f : -1.0f);
		d.radio = 22.0f + azar() * 12.0f;
		d.altura = 13.0f + azar() * 8.0f;
		d.fase = azar() * 6.28f;
		d.pos = glm::vec3(jp.x + cosf(d.ang) * d.radio, jp.y + d.altura + 35.0f, jp.z + sinf(d.ang) * d.radio);
		d.hp = DRON_VIDA;
		d.vivo = true;
		d.tDisparo = 2.0f + azar() * 2.5f;
		d.modelo->setActive(true);
		aplicar(d, 0.0f);
	}
	void disparar(const Dron& d, const glm::vec3& jp) {
		glm::vec3 objetivo = jp + glm::vec3(0.0f, 2.2f, 0.0f);
		glm::vec3 dir = objetivo - d.pos;
		float dist = glm::length(dir);
		if (dist < 1.0f || dist > DRON_ALCANCE)
			return;
		Proyectil p;
		p.pos = d.pos;
		p.vel = dir / dist * DRON_VEL_BALA;
		p.vida = 5.0f;
		proyectiles.push_back(p);
	}

public:
	Drones(Camera* camara, Combate* cmb, Terreno* terreno, std::vector<Model*>& escena)
		: cam(camara), combate(cmb), ter(terreno) {
		for (int i = 0; i < DRON_CANTIDAD; i++) {
			Dron d;
			d.modelo = new Model("models/Dron/dron.glb", cam);
			Model* solido = (Model*)d.modelo->getModelAttributes()->at(0).hitbox;
			if (solido != NULL) {
				delete solido;
				d.modelo->getModelAttributes()->at(0).hitbox = NULL;
			}
			d.modelo->ignoreAABB = true;
			d.modelo->walkeable = false;
			glm::vec3 esc(DRON_ESCALA);
			d.modelo->setScale(&esc);
			d.modelo->setActive(false);
			escena.emplace_back(d.modelo);
			drones.push_back(d);
		}
		// proyectil
		bala = new Billboard((WCHAR*)L"billboards/bala_roja.png", 1.8f, 1.8f, 0.0f, 0.0f, 0.0f, cam);
	}
	virtual ~Drones() {
		delete bala;
	}

	bool estaActivo() const { return activo; }
	int getVivos() const {
		int n = 0;
		for (size_t i = 0; i < drones.size(); i++)
			if (drones[i].vivo) n++;
		return n;
	}

	// invocar drones
	void invocar(const glm::vec3& jp) {
		activo = true;
		tRetirada = 0.0f;
		for (size_t i = 0; i < drones.size(); i++)
			aparecer(drones[i], jp);
	}
	// retirar drones
	void retirar() {
		if (!activo)
			return;
		activo = false;
		tRetirada = 2.5f;
		proyectiles.clear();
	}
	void limpiarProyectiles() { proyectiles.clear(); }

	// actualizar drones
	void actualizar(float dt, const glm::vec3& jp) {
		reloj += dt;
		// retirada
		if (!activo) {
			if (tRetirada > 0.0f) {
				tRetirada -= dt;
				for (size_t i = 0; i < drones.size(); i++) {
					Dron& d = drones[i];
					if (!d.vivo) continue;
					d.pos.y += 30.0f * dt;
					aplicar(d, d.modelo->getRotY());
					if (tRetirada <= 0.0f) {
						d.vivo = false;
						d.modelo->setActive(false);
					}
				}
			}
			return;
		}
		// drones
		for (size_t i = 0; i < drones.size(); i++) {
			Dron& d = drones[i];
			if (!d.vivo) {
				d.tReaparicion -= dt;
				if (d.tReaparicion <= 0.0f)
					aparecer(d, jp);
				continue;
			}
			d.ang += d.vel * dt;
			glm::vec3 meta(jp.x + cosf(d.ang) * d.radio,
				jp.y + d.altura + sinf(reloj * 1.7f + d.fase) * 0.8f,
				jp.z + sinf(d.ang) * d.radio);
			float suelo = ter->Superficie(meta.x, meta.z) + 8.0f;
			if (meta.y < suelo) meta.y = suelo;
			float k = 1.0f - expf(-1.8f * dt);
			d.pos += (meta - d.pos) * k;
			float giro = glm::degrees(atan2f(jp.x - d.pos.x, jp.z - d.pos.z)) + DRON_ROT_OFFSET;
			aplicar(d, giro);
			d.tDisparo -= dt;
			if (d.tDisparo <= 0.0f) {
				d.tDisparo = 2.4f + azar() * 2.0f;
				if (!jugadorMuerto)
					disparar(d, jp);
			}
		}
		// proyectiles
		glm::vec3 pecho = jp + glm::vec3(0.0f, 2.2f, 0.0f);
		for (size_t i = 0; i < proyectiles.size();) {
			Proyectil& p = proyectiles[i];
			p.pos += p.vel * dt;
			p.vida -= dt;
			bool quitar = false;
			if (!jugadorMuerto && glm::length(p.pos - pecho) < 2.5f) {
				combate->danoJugador(DRON_DANO);
				quitar = true;
			} else if (p.vida <= 0.0f || combate->puntoEnObstaculo(p.pos) || p.pos.y < ter->Superficie(p.pos.x, p.pos.z)) {
				quitar = true;
			}
			if (quitar) proyectiles.erase(proyectiles.begin() + i);
			else i++;
		}
	}

	// dibujar proyectiles
	void dibujar() {
		for (size_t i = 0; i < proyectiles.size(); i++) {
			glm::vec3 p = proyectiles[i].pos;
			bala->setTranslate(&p);
			bala->Draw();
		}
	}

	// ObjetivoAereo
	int probarRayo(const glm::vec3& o, const glm::vec3& d, float tMax, float& tHit) override {
		int mejor = -1;
		float tMejor = tMax;
		for (size_t i = 0; i < drones.size(); i++) {
			if (!drones[i].vivo) continue;
			glm::vec3 oc = o - drones[i].pos;
			float b = glm::dot(oc, d);
			float c = glm::dot(oc, oc) - DRON_RADIO_IMPACTO * DRON_RADIO_IMPACTO;
			float disc = b * b - c;
			if (disc < 0.0f) continue;
			float t = -b - sqrtf(disc);
			if (t < 0.0f) continue;
			if (t < tMejor) {
				tMejor = t;
				mejor = (int)i;
			}
		}
		if (mejor >= 0)
			tHit = tMejor;
		return mejor;
	}
	// aplicar disparo
	bool golpear(int indice) override {
		if (indice < 0 || indice >= (int)drones.size()) return false;
		Dron& d = drones[indice];
		if (!d.vivo) return false;
		d.hp--;
		if (d.hp > 0) return false;
		d.vivo = false;
		d.modelo->setActive(false);
		d.tReaparicion = 1.0e9f;
		return true;
	}
};

#endif
