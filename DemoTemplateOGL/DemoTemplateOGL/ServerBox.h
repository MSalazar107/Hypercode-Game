#ifndef SERVERBOX_H
#define SERVERBOX_H
// ServerBox: edificio con terminales
#include <vector>
#include <cmath>
#include "Base/model.h"
#include "CollitionBox.h"
#include "Terreno.h"
#include "Combate.h"
#include "Plataformas.h"

static const float SB_SCALE = 2.5f;
static const float SB_DOOR_OPEN = 3.46f * SB_SCALE;
static const float SB_MEDIO = 6.0f * SB_SCALE;
// floppy disk
static const float FLOPPY_ESCALA = 0.25f;
static const float FLOPPY_PIVOTE_Z = -4.70f * FLOPPY_ESCALA;

class ServerBox {
public:
	enum Fase { PUERTA = 0, INTERIOR, FLOPPY, COMPLETO };

private:
	Camera* cam;
	Terreno* ter;
	Model* puerta = NULL;
	Model* floppy = NULL;
	glm::vec3 base = glm::vec3(0.0f);
	glm::vec3 puertaCerrada = glm::vec3(0.0f);
	glm::vec3 termExt = glm::vec3(0.0f);
	glm::vec3 termInt = glm::vec3(0.0f);
	glm::vec3 floppyPos = glm::vec3(0.0f);
	float pisoY = 0.0f;
	bool aereo = false;
	int minijuegoExt = 0, minijuegoInt = 1;
	Fase fase = PUERTA;
	float puertaDesp = 0.0f, puertaMeta = 0.0f;
	bool floppyVisible = false;
	float tFloppy = 0.0f;
	bool salidaAvisada = false;

	// quitar colision
	static void quitarCaja(Model* m) {
		Model* solido = (Model*)m->getModelAttributes()->at(0).hitbox;
		if (solido != NULL) {
			delete solido;
			m->getModelAttributes()->at(0).hitbox = NULL;
		}
	}

public:
	// crear Server Box
	ServerBox(Camera* camara, Terreno* terreno, Combate* combate, std::vector<Model*>& escena,
		float x, float z, float alturaAerea, int mjExterior, int mjInterior)
		: cam(camara), ter(terreno), aereo(alturaAerea >= 0.0f), minijuegoExt(mjExterior), minijuegoInt(mjInterior) {
		const float S = SB_SCALE;
		pisoY = aereo ? alturaAerea : ter->Superficie(x, z);
		base = glm::vec3(x, pisoY - 0.05f * S, z);
		glm::vec3 scale(S, S, S);
		glm::vec3 pos;

		// edificio
		Model* edificio = new Model("models/ServerBox/server_box_building.glb", cam);
		pos = base;
		edificio->setTranslate(&pos);
		edificio->setNextTranslate(&pos);
		edificio->setScale(&scale);
		quitarCaja(edificio);
		edificio->ignoreAABB = true;
		edificio->walkeable = false;
		escena.emplace_back(edificio);

		// paredes
		struct Box { glm::vec3 mn, mx; };
		const Box walls[] = {
			{ glm::vec3(-5.5f, 0.0f, -6.0f), glm::vec3( 5.5f, 6.8f, -5.5f) },
			{ glm::vec3(-6.0f, 0.0f, -6.0f), glm::vec3(-5.5f, 6.8f,  6.0f) },
			{ glm::vec3( 5.5f, 0.0f, -6.0f), glm::vec3( 6.0f, 6.8f,  6.0f) },
			{ glm::vec3(-5.5f, 0.0f,  5.5f), glm::vec3(-1.5f, 6.8f,  6.0f) },
			{ glm::vec3( 1.5f, 0.0f,  5.5f), glm::vec3( 5.5f, 6.8f,  6.0f) },
			{ glm::vec3(-1.5f, 3.5f,  5.5f), glm::vec3( 1.5f, 6.8f,  6.0f) },
			{ glm::vec3(-6.0f, 6.8f, -6.0f), glm::vec3( 6.0f, 7.0f,  6.0f) }
		};
		for (const Box& b : walls) {
			glm::vec3 center = base + (b.mn + b.mx) * 0.5f * S;
			glm::vec3 half = (b.mx - b.mn) * 0.5f * S;
			CollitionBox* wall = new CollitionBox(center.x, center.y, center.z, half.x, half.y, half.z, cam);
			wall->setNextTranslate(&center);
			wall->ignoreAABB = true;
			wall->walkeable = false;
			escena.emplace_back(wall);
			combate->agregarObstaculo(center - half, center + half);
		}
		if (!aereo)
			combate->agregarZonaVedada(glm::vec3(x - SB_MEDIO - 8.0f, 0.0f, z - SB_MEDIO - 8.0f),
				glm::vec3(x + SB_MEDIO + 8.0f, 0.0f, z + SB_MEDIO + 16.0f));

		// puerta
		puerta = new Model("models/ServerBox/server_box_door.glb", cam);
		puertaCerrada = base;
		puerta->setTranslate(&puertaCerrada);
		puerta->setNextTranslate(&puertaCerrada);
		puerta->setScale(&scale);
		puerta->ignoreAABB = true;
		puerta->walkeable = false;
		escena.emplace_back(puerta);

		// terminales
		float zExt = base.z + 6.5f * S;
		float xExt = base.x + 2.8f * S;
		termExt = glm::vec3(xExt, aereo ? pisoY : ter->Superficie(xExt, zExt), zExt);
		termInt = glm::vec3(base.x, pisoY, base.z);
		glm::vec3 termPos[2] = { termExt, termInt };
		for (int i = 0; i < 2; i++) {
			Model* term = new Model("models/ServerBox/server_box_terminal.glb", cam);
			term->setTranslate(&termPos[i]);
			term->setNextTranslate(&termPos[i]);
			term->setScale(&scale);
			term->ignoreAABB = true;
			term->walkeable = false;
			escena.emplace_back(term);
		}

		// floppy
		floppy = new Model("models/key/floppy_disk.glb", cam);
		floppyPos = glm::vec3(termInt.x, termInt.y + 3.5f, termInt.z + 4.0f);
		pos = floppyPos;
		floppy->setTranslate(&pos);
		floppy->setNextTranslate(&pos);
		glm::vec3 fEsc(FLOPPY_ESCALA);
		floppy->setScale(&fEsc);
		quitarCaja(floppy);
		floppy->ignoreAABB = true;
		floppy->walkeable = false;
		floppy->setActive(false);
		escena.emplace_back(floppy);
	}

	// consultas
	Fase getFase() const { return fase; }
	void setFase(Fase f) { fase = f; }
	bool esAereo() const { return aereo; }
	int getMinijuegoExterior() const { return minijuegoExt; }
	int getMinijuegoInterior() const { return minijuegoInt; }
	const glm::vec3& getBase() const { return base; }
	const glm::vec3& getTerminalExterior() const { return termExt; }
	const glm::vec3& getTerminalInterior() const { return termInt; }
	const glm::vec3& getPosicionFloppy() const { return floppyPos; }
	bool getSalidaAvisada() const { return salidaAvisada; }
	void setSalidaAvisada(bool v) { salidaAvisada = v; }

	// dentro del edificio
	bool dentro(const glm::vec3& p) const {
		return fabsf(p.x - base.x) < SB_MEDIO + 0.5f && fabsf(p.z - base.z) < SB_MEDIO + 0.5f;
	}
	// superficie del piso
	Soporte getSoportePiso() const {
		return Soporte(base.x - SB_MEDIO, base.z - SB_MEDIO, base.x + SB_MEDIO, base.z + SB_MEDIO, pisoY, aereo);
	}

	// acciones
	void abrirPuerta() { puertaMeta = SB_DOOR_OPEN; }

	// aparecer floppy
	void mostrarFloppy(const glm::vec3& jugador) {
		glm::vec2 haciaDash(jugador.x - termInt.x, jugador.z - termInt.z);
		float distDash = glm::length(haciaDash);
		if (distDash < 0.01f) haciaDash = glm::vec2(0.0f, 1.0f);
		else haciaDash /= distDash;
		float distFloppy = glm::clamp(distDash * 0.5f, 3.5f, 6.0f);
		floppyPos = glm::vec3(termInt.x + haciaDash.x * distFloppy, jugador.y + 3.2f, termInt.z + haciaDash.y * distFloppy);
		floppyVisible = true;
		tFloppy = 0.0f;
		floppy->setActive(true);
	}
	bool floppyAlAlcance(const glm::vec3& p, float radio) const {
		return floppyVisible && fase == FLOPPY && glm::length(glm::vec2(p.x - floppyPos.x, p.z - floppyPos.z)) < radio;
	}
	void tomarFloppy() {
		floppyVisible = false;
		floppy->setActive(false);
		fase = COMPLETO;
	}

	// actualizar puerta y floppy
	void actualizar(float dt) {
		if (puertaDesp != puertaMeta) {
			float paso = 6.0f * dt;
			if (puertaDesp < puertaMeta) puertaDesp = glm::min(puertaDesp + paso, puertaMeta);
			else puertaDesp = glm::max(puertaDesp - paso, puertaMeta);
			glm::vec3 pos = puertaCerrada + glm::vec3(0.0f, puertaDesp, 0.0f);
			puerta->setTranslate(&pos);
			puerta->setNextTranslate(&pos);
		}
		if (floppyVisible) {
			// floppy flotante
			tFloppy += dt;
			float ang = glm::mod(tFloppy * 90.0f, 360.0f);
			float rad = glm::radians(ang);
			glm::vec3 centro = floppyPos + glm::vec3(0.0f, 0.35f * glm::sin(tFloppy * 2.5f), 0.0f);
			glm::vec3 pos = centro - glm::vec3(FLOPPY_PIVOTE_Z * glm::sin(rad), 0.0f, FLOPPY_PIVOTE_Z * glm::cos(rad));
			floppy->setTranslate(&pos);
			floppy->setNextTranslate(&pos);
			floppy->setRotY(ang);
		}
	}
};

#endif
