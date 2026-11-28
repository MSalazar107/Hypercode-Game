#ifndef CLIMA_H
#define CLIMA_H
// Clima: lluvia e inundacion
#include <vector>
#include "Base/Utilities.h"
#include "Base/camera.h"
#include "Water.h"
#include "Hackeo.h"

static const int   CLM_GOTAS = 150;
static const float CLM_SUBIDA = 1.1f;
static const float CLM_BAJADA = 2.5f;

class Clima {
private:
	struct Gota {
		float x, y, vel, largo;
		int color;
	};
	Lienzo* lienzo;
	Water* agua;
	std::vector<Gota> gotas;
	bool activo = false;
	float intensidad = 0.0f;
	float nivel;
	float nivelBase;
	float nivelMax;
	unsigned int wPrev = 0, hPrev = 0;

	void sembrar() {
		float W = (float)SCR_WIDTH, H = (float)SCR_HEIGHT;
		gotas.clear();
		for (int i = 0; i < CLM_GOTAS; i++) {
			Gota g;
			g.x = hkRand01() * W;
			g.y = hkRand01() * H;
			g.vel = 700.0f + hkRand01() * 500.0f;
			g.largo = 14.0f + hkRand01() * 24.0f;
			float c = hkRand01();
			g.color = c < 0.75f ? HK_CYAN : (c < 0.90f ? HK_BLANCO : HK_VERDE);
			gotas.push_back(g);
		}
		wPrev = SCR_WIDTH;
		hPrev = SCR_HEIGHT;
	}
	void colocarAgua() {
		glm::vec3 pos(0.0f, nivel, 0.0f);
		agua->setTranslate(&pos);
	}

public:
	Clima(Camera* cam, Water* plano, float alturaBase, float alturaMax)
		: agua(plano), nivel(alturaBase), nivelBase(alturaBase), nivelMax(alturaMax) {
		lienzo = new Lienzo(cam);
		lienzo->setEscala(1.0f);
		lienzo->setOrigen(0.0f, 0.0f);
		sembrar();
		colocarAgua();
	}
	~Clima() {
		delete lienzo;
	}

	void iniciar() { activo = true; }
	void detener() { activo = false; }
	bool estaActivo() const { return activo; }
	float getNivelAgua() const { return nivel; }
	bool hayAgua() const { return nivel > nivelBase + 0.05f; }

	void actualizar(float dt) {
		// intensidad de la lluvia
		float meta = activo ? 1.0f : 0.0f;
		intensidad += (meta - intensidad) * hkMin(1.0f, dt * 1.5f);
		if (!activo && intensidad < 0.02f)
			intensidad = 0.0f;
		// nivel del agua
		float antes = nivel;
		if (activo) nivel = hkMin(nivel + CLM_SUBIDA * dt, nivelMax);
		else nivel = hkMax(nivel - CLM_BAJADA * dt, nivelBase);
		if (nivel != antes)
			colocarAgua();
		// caida de gotas
		if (SCR_WIDTH != wPrev || SCR_HEIGHT != hPrev)
			sembrar();
		if (intensidad > 0.0f) {
			float W = (float)SCR_WIDTH, H = (float)SCR_HEIGHT;
			for (size_t i = 0; i < gotas.size(); i++) {
				Gota& g = gotas[i];
				g.y += g.vel * dt;
				if (g.y > H) {
					g.y = -g.largo;
					g.x = hkRand01() * W;
				}
			}
		}
	}

	// dibujar agua
	void dibujarAgua() {
		if (hayAgua())
			agua->Draw();
	}
	// dibujar lluvia
	void dibujarLluvia() {
		if (intensidad <= 0.01f)
			return;
		setDepthTest(false);
		size_t n = (size_t)((float)gotas.size() * intensidad);
		for (size_t i = 0; i < n; i++)
			lienzo->rect(gotas[i].color, gotas[i].x, gotas[i].y, 2.0f, gotas[i].largo);
		setDepthTest(true);
	}
};

#endif
