#ifndef COMBATE_H
#define COMBATE_H
// Combate: disparo, enemigos y HUD
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include "Base/Utilities.h"
#include "Base/camera.h"
#include "Base/model.h"
#include "Terreno.h"
#include "InputDevices/KeyboardInput.h"
#include "Hackeo.h"
#include "Pistola.h"

extern bool minijuegoActivo;
extern bool jugadorMuerto;

// parametros de ajuste
// clips de animacion
static const int   CB_ANIM_IDLE       = 0;
static const int   CB_ANIM_CORRER     = 1;
static const int   CB_ANIM_GOLPE      = 2;
static const int   CB_VIDA_MAX        = 100;
static const int   CB_CARGADOR        = 12;
static const int   CB_RESERVA_INICIAL = 48;
static const float CB_CADENCIA        = 0.20f;
static const float CB_RECARGA         = 1.5f;
static const float CB_ALCANCE         = 160.0f;
static const float CB_LIMITE_MAPA     = 152.0f;
static const float CB_DURACION_MUERTE = 0.7f;

static inline bool cbRayAABB(const glm::vec3& o, const glm::vec3& d, const glm::vec3& mn, const glm::vec3& mx, float& tEntrada) {
	float t0 = 0.0f, t1 = 1.0e9f;
	for (int i = 0; i < 3; i++) {
		if (fabsf(d[i]) < 1.0e-6f) {
			if (o[i] < mn[i] || o[i] > mx[i]) return false;
		} else {
			float a = (mn[i] - o[i]) / d[i];
			float b = (mx[i] - o[i]) / d[i];
			if (a > b) { float tmp = a; a = b; b = tmp; }
			if (a > t0) t0 = a;
			if (b < t1) t1 = b;
			if (t0 > t1) return false;
		}
	}
	if (t0 <= 0.0f) return false;
	tEntrada = t0;
	return true;
}

// rayo contra cilindro
static inline bool cbRayCilindro(const glm::vec3& o, const glm::vec3& d, const glm::vec3& c, float r, float yMin, float yMax, float& tHit) {
	float ox = o.x - c.x, oz = o.z - c.z;
	float a = d.x * d.x + d.z * d.z;
	float t1, t2;
	if (a < 1.0e-6f) {
		if (ox * ox + oz * oz > r * r) return false;
		t1 = 0.0f;
		t2 = 10000.0f;
	} else {
		float b = 2.0f * (ox * d.x + oz * d.z);
		float cc = ox * ox + oz * oz - r * r;
		float disc = b * b - 4.0f * a * cc;
		if (disc < 0.0f) return false;
		float s = sqrtf(disc);
		t1 = (-b - s) / (2.0f * a);
		t2 = (-b + s) / (2.0f * a);
	}
	if (t2 < 0.0f) return false;
	if (t1 < 0.0f) t1 = 0.0f;
	float y1 = o.y + d.y * t1;
	float y2 = o.y + d.y * t2;
	float lo = y1 < y2 ? y1 : y2;
	float hi = y1 < y2 ? y2 : y1;
	if (hi < yMin || lo > yMax) return false;
	tHit = t1;
	return true;
}

struct CbObstaculo {
	glm::vec3 mn, mx;
};

// interfaz de objetivos aereos
class ObjetivoAereo {
public:
	virtual ~ObjetivoAereo() {}
	// rayo contra objetivos
	virtual int probarRayo(const glm::vec3& o, const glm::vec3& d, float tMax, float& tHit) = 0;
	// aplicar disparo
	virtual bool golpear(int indice) = 0;
};

// clase Enemigo
class Enemigo {
public:
	enum Tipo { CONSTRUCT = 0, BUG = 1 };
	enum Estado { VIVO = 0, MURIENDO = 1, MUERTO = 2 };
private:
	Model* modelo = NULL;
	int tipo = CONSTRUCT;
	int estado = VIVO;
	int hp = 1;
	glm::vec3 spawn = glm::vec3(0.0f);
	glm::vec3 pos = glm::vec3(0.0f);
	glm::vec3 escalaBase = glm::vec3(1.0f);
	float rotY = 0.0f;
	float rotOffset = 0.0f;
	float offsetY = 0.0f;
	float alto = 4.5f;
	float radio = 1.6f;
	float velocidad = 12.0f;
	float aggro = 55.0f;
	float rango = 5.0f;
	float parar = 4.0f;
	int   dano = 10;
	float cadenciaAtaque = 1.2f;
	float tAtaque = 0.0f;
	float tAturdido = 0.0f;
	float tPulso = 0.0f;
	float tMuerte = 0.0f;
	bool alerta = false;
	int   anim = 0;
public:
	// Get/Set
	Model* getModelo() const { return modelo; }
	void setModelo(Model* v) { modelo = v; }
	int getTipo() const { return tipo; }
	void setTipo(int v) { tipo = v; }
	int getEstado() const { return estado; }
	void setEstado(int v) { estado = v; }
	int getHp() const { return hp; }
	void setHp(int v) { hp = v; }
	const glm::vec3& getSpawn() const { return spawn; }
	void setSpawn(const glm::vec3& v) { spawn = v; }
	const glm::vec3& getPos() const { return pos; }
	void setPos(const glm::vec3& v) { pos = v; }
	const glm::vec3& getEscalaBase() const { return escalaBase; }
	void setEscalaBase(const glm::vec3& v) { escalaBase = v; }
	float getRotY() const { return rotY; }
	void setRotY(float v) { rotY = v; }
	float getRotOffset() const { return rotOffset; }
	void setRotOffset(float v) { rotOffset = v; }
	float getOffsetY() const { return offsetY; }
	void setOffsetY(float v) { offsetY = v; }
	float getAlto() const { return alto; }
	void setAlto(float v) { alto = v; }
	float getRadio() const { return radio; }
	void setRadio(float v) { radio = v; }
	float getVelocidad() const { return velocidad; }
	void setVelocidad(float v) { velocidad = v; }
	float getAggro() const { return aggro; }
	void setAggro(float v) { aggro = v; }
	float getRango() const { return rango; }
	void setRango(float v) { rango = v; }
	float getParar() const { return parar; }
	void setParar(float v) { parar = v; }
	int getDano() const { return dano; }
	void setDano(int v) { dano = v; }
	float getCadenciaAtaque() const { return cadenciaAtaque; }
	void setCadenciaAtaque(float v) { cadenciaAtaque = v; }
	float getTAtaque() const { return tAtaque; }
	void setTAtaque(float v) { tAtaque = v; }
	float getTAturdido() const { return tAturdido; }
	void setTAturdido(float v) { tAturdido = v; }
	float getTPulso() const { return tPulso; }
	void setTPulso(float v) { tPulso = v; }
	float getTMuerte() const { return tMuerte; }
	void setTMuerte(float v) { tMuerte = v; }
	int getAnim() const { return anim; }
	void setAnim(int v) { anim = v; }
	bool getAlerta() const { return alerta; }
	void setAlerta(bool v) { alerta = v; }
	// atajos de posicion
	void setPosXZ(float x, float z) { pos.x = x; pos.z = z; }
	void setPosY(float y) { pos.y = y; }
	bool estaVivo() const { return estado == VIVO; }
};

class Combate {
private:
	Camera* cam;
	Lienzo* lienzo;
	Pistola* arma;
	std::vector<Enemigo> enemigos;
	std::vector<CbObstaculo> obstaculos;
	std::vector<CbObstaculo> zonasVedadas;
	ObjetivoAereo* aereos = NULL;

	// jugador
	int vida = CB_VIDA_MAX;
	int municion = CB_CARGADOR;
	int reserva = CB_RESERVA_INICIAL;
	bool recargando = false;
	float tRecarga = 0.0f;
	float tCadencia = 0.0f;
	float tDano = 0.0f;
	float tImpacto = 0.0f;
	bool impactoMortal = false;
	bool prevR = false, prevEnter = false;
	bool spawnGuardado = false;
	glm::vec3 spawnJugador = glm::vec3(0.0f);

	// HUD
	Texto *tVida = NULL, *tMun = NULL, *tEnem = NULL, *tInfo = NULL, *tMuerto1 = NULL, *tMuerto2 = NULL, *tAyuda = NULL;
	std::wstring uVida, uMun, uEnem, uInfo;
	unsigned int wPrev = 0, hPrev = 0;

	void borrarTextos() {
		delete tVida;    tVida = NULL;
		delete tMun;     tMun = NULL;
		delete tEnem;    tEnem = NULL;
		delete tInfo;    tInfo = NULL;
		delete tMuerto1; tMuerto1 = NULL;
		delete tMuerto2; tMuerto2 = NULL;
		delete tAyuda;   tAyuda = NULL;
	}
	void crearTextos() {
		borrarTextos();
		float W = (float)SCR_WIDTH, H = (float)SCR_HEIGHT;
		uVida = L"VIDA 100";
		uMun = L"MUNICION 12 / 48";
		uEnem = L"ENEMIGOS 0";
		uInfo = L"RECARGANDO...";
		tVida = lienzo->texto(uVida, 34.0f, H - 92.0f, 0.30f);
		tMun = lienzo->texto(uMun, W - 306.0f, H - 92.0f, 0.30f);
		tEnem = lienzo->texto(uEnem, W - 250.0f, 20.0f, 0.30f);
		tInfo = lienzo->texto(uInfo, W * 0.5f - 90.0f, H * 0.5f + 50.0f, 0.35f);
		tMuerto1 = lienzo->texto(L"HAS MUERTO", W * 0.5f - 100.0f, H * 0.5f - 60.0f, 0.60f);
		tMuerto2 = lienzo->texto(L"ENTER PARA REINTENTAR", W * 0.5f - 122.0f, H * 0.5f + 10.0f, 0.35f);
		tAyuda = lienzo->texto(L"F O CLIC: DISPARAR    R: RECARGAR", W * 0.5f - 170.0f, H - 30.0f, 0.25f);
		wPrev = SCR_WIDTH;
		hPrev = SCR_HEIGHT;
	}
	static void setTexto(Texto* t, std::wstring& ultimo, const std::wstring& nuevo) {
		if (t == NULL || nuevo == ultimo) return;
		ultimo = nuevo;
		std::wstring tmp = nuevo;
		t->initTexto(tmp);
	}

	// enemigos
	bool bloqueado(float x, float z, float radio, float y0, float y1) const {
		if (fabsf(x) > CB_LIMITE_MAPA || fabsf(z) > CB_LIMITE_MAPA) return true;
		for (size_t i = 0; i < obstaculos.size(); i++) {
			const CbObstaculo& o = obstaculos[i];
			if (y1 < o.mn.y || y0 > o.mx.y) continue;
			if (x + radio > o.mn.x && x - radio < o.mx.x && z + radio > o.mn.z && z - radio < o.mx.z)
				return true;
		}
		return false;
	}
	bool enZonaVedada(float x, float z) const {
		for (size_t i = 0; i < zonasVedadas.size(); i++) {
			const CbObstaculo& o = zonasVedadas[i];
			if (x > o.mn.x && x < o.mx.x && z > o.mn.z && z < o.mx.z)
				return true;
		}
		return false;
	}
	// movimiento de enemigo
	void mover(Enemigo& e, float dx, float dz, float dist) {
		float r = e.getRadio() * 0.6f;
		float nx = e.getPos().x + dx * dist, nz = e.getPos().z + dz * dist;
		if (!bloqueado(nx, nz, r, e.getPos().y - e.getOffsetY(), e.getPos().y - e.getOffsetY() + e.getAlto())) e.setPosXZ(nx, nz);
		else if (!bloqueado(nx, e.getPos().z, r, e.getPos().y - e.getOffsetY(), e.getPos().y - e.getOffsetY() + e.getAlto())) e.setPosXZ(nx, e.getPos().z);
		else if (!bloqueado(e.getPos().x, nz, r, e.getPos().y - e.getOffsetY(), e.getPos().y - e.getOffsetY() + e.getAlto())) e.setPosXZ(e.getPos().x, nz);
	}
	void aplicar(Enemigo& e, float mulEscala) {
		glm::vec3 p = e.getPos();
		e.getModelo()->setTranslate(&p);
		e.getModelo()->setNextTranslate(&p);
		float ang = e.getRotY() + e.getRotOffset();
		e.getModelo()->setRotY(ang);
		e.getModelo()->setNextRotY(ang);
		glm::vec3 s = e.getEscalaBase() * mulEscala;
		e.getModelo()->setScale(&s);
	}
	// cambiar animacion
	void ponerAnimacion(Enemigo& e, int clip) {
		if (e.getTipo() != Enemigo::CONSTRUCT || e.getAnim() == clip) return;
		e.getModelo()->setAnimation(clip);
		e.setAnim(clip);
	}
	// animacion segun estado
	void elegirAnimacion(Enemigo& e, float dist) {
		int clip = CB_ANIM_IDLE;
		if (e.getAlerta() && !jugadorMuerto)
			clip = (dist <= e.getRango()) ? CB_ANIM_GOLPE : CB_ANIM_CORRER;
		ponerAnimacion(e, clip);
	}
	void reiniciarEnemigo(Enemigo& e, Terreno* ter) {
		e.setEstado(Enemigo::VIVO);
		e.setHp((e.getTipo() == Enemigo::CONSTRUCT) ? (2 + rand() % 2) : 1);
		e.setPos(e.getSpawn());
		e.setPosY(ter->Superficie(e.getPos().x, e.getPos().z) + e.getOffsetY());
		e.setTAtaque(0.0f);
		e.setTAturdido(0.0f);
		e.setTPulso(0.0f);
		e.setTMuerte(0.0f);
		e.setAlerta(false);
		ponerAnimacion(e, CB_ANIM_IDLE);
		e.getModelo()->setActive(true);
		aplicar(e, 1.0f);
	}
	void golpear(Enemigo& e, const glm::vec3& jp) {
		e.setHp(e.getHp() - 1);
		e.setAlerta(true);
		e.setTAturdido(0.25f);
		// retroceso
		float dx = e.getPos().x - jp.x, dz = e.getPos().z - jp.z;
		float l = sqrtf(dx * dx + dz * dz);
		if (l > 0.001f) mover(e, dx / l, dz / l, 1.2f);
		tImpacto = 0.15f;
		impactoMortal = false;
		if (e.getHp() <= 0) {
			e.setEstado(Enemigo::MURIENDO);
			e.setTMuerte(0.0f);
			tImpacto = 0.3f;
			impactoMortal = true;
		}
	}
	void actualizarEnemigos(float dt, Terreno* ter, const glm::vec3& jp) {
		for (size_t i = 0; i < enemigos.size(); i++) {
			Enemigo& e = enemigos[i];
			if (e.getEstado() == Enemigo::MUERTO) continue;
			float suelo = ter->Superficie(e.getPos().x, e.getPos().z);
			if (e.getEstado() == Enemigo::MURIENDO) {
				e.setTMuerte(e.getTMuerte() + dt);
				float k = 1.0f - e.getTMuerte() / CB_DURACION_MUERTE;
				if (k <= 0.02f) {
					e.setEstado(Enemigo::MUERTO);
					e.getModelo()->setActive(false);
					continue;
				}
				e.setPosY(suelo + e.getOffsetY());
				aplicar(e, k);
				continue;
			}
			float dx = jp.x - e.getPos().x, dz = jp.z - e.getPos().z;
			float dist = sqrtf(dx * dx + dz * dz);
			if (dist > 0.001f)
				e.setRotY(glm::degrees(atan2f(dx, dz)));
			if (e.getTAtaque() > 0.0f) e.setTAtaque(e.getTAtaque() - dt);
			if (e.getTPulso() > 0.0f) e.setTPulso(e.getTPulso() - dt);
			if (e.getTAturdido() > 0.0f) {
				e.setTAturdido(e.getTAturdido() - dt);
			} else if (!jugadorMuerto && (e.getAlerta() || dist < e.getAggro())) {
				e.setAlerta(true);
				if (dist > e.getParar() && dist > 0.001f) {
					float paso = e.getVelocidad() * dt;
					if (paso > dist - e.getParar()) paso = dist - e.getParar();
					mover(e, dx / dist, dz / dist, paso);
				}
				// ataque
				if (dist <= e.getRango() && e.getTAtaque() <= 0.0f && fabsf(jp.y - suelo) < 6.0f) {
					e.setTAtaque(e.getCadenciaAtaque());
					e.setTPulso(0.18f);
					recibirDano(e.getDano());
				}
			}
			// separacion entre enemigos
			for (size_t j = 0; j < enemigos.size(); j++) {
				if (j == i || enemigos[j].getEstado() != Enemigo::VIVO) continue;
				float sx = e.getPos().x - enemigos[j].getPos().x, sz = e.getPos().z - enemigos[j].getPos().z;
				float sd = sqrtf(sx * sx + sz * sz);
				float minimo = e.getRadio() + enemigos[j].getRadio();
				if (sd < minimo && sd > 0.001f)
					mover(e, sx / sd, sz / sd, (minimo - sd) * 0.5f);
			}
			elegirAnimacion(e, dist);
			e.setPosY(suelo + e.getOffsetY());
			aplicar(e, e.getTPulso() > 0.0f ? 1.12f : 1.0f);
		}
	}
	void recibirDano(int d) {
		if (jugadorMuerto) return;
		vida -= d;
		tDano = 0.3f;
		if (vida <= 0) {
			vida = 0;
			jugadorMuerto = true;
		}
	}

	// funcion de disparo
	void disparar(Model* jugador) {
		municion--;
		tCadencia = CB_CADENCIA;
		glm::vec3 jp = *jugador->getTranslate();
		glm::vec3 o = jp;
		o.y += cam->getCharacterHeight();
		// direccion de la mira
		float yaw = glm::radians(cam->getYaw()), pitch = glm::radians(cam->getPitch());
		glm::vec3 d(cosf(pitch) * sinf(yaw), -sinf(pitch), -cosf(pitch) * cosf(yaw));
		float tPared = CB_ALCANCE;
		for (size_t i = 0; i < obstaculos.size(); i++) {
			float t;
			if (cbRayAABB(o, d, obstaculos[i].mn, obstaculos[i].mx, t) && t < tPared)
				tPared = t;
		}
		int mejor = -1;
		float tMejor = tPared;
		for (size_t i = 0; i < enemigos.size(); i++) {
			Enemigo& e = enemigos[i];
			if (e.getEstado() != Enemigo::VIVO) continue;
			float base = e.getPos().y - e.getOffsetY();
			float t;
			if (cbRayCilindro(o, d, e.getPos(), e.getRadio(), base, base + e.getAlto(), t) && t < tMejor) {
				tMejor = t;
				mejor = (int)i;
			}
		}
		// disparo a drones
		int dron = -1;
		if (aereos != NULL) {
			float tDron = 0.0f;
			int k = aereos->probarRayo(o, d, tMejor, tDron);
			if (k >= 0 && tDron < tMejor) {
				dron = k;
				tMejor = tDron;
				mejor = -1;
			}
		}
		arma->disparo(o + d * tMejor);
		if (dron >= 0) {
			bool destruido = aereos->golpear(dron);
			tImpacto = destruido ? 0.3f : 0.15f;
			impactoMortal = destruido;
		} else if (mejor >= 0) {
			golpear(enemigos[mejor], jp);
		}
	}
	void iniciarRecarga() {
		recargando = true;
		tRecarga = CB_RECARGA;
	}

public:
	Combate(Camera* camara) : cam(camara) {
		lienzo = new Lienzo(camara);
		arma = new Pistola(camara);
		lienzo->setEscala(1.0f);
		lienzo->setOrigen(0.0f, 0.0f);
		crearTextos();
	}
	~Combate() {
		borrarTextos();
		delete lienzo;
		delete arma;
	}

	// registrar enemigo
	void agregarEnemigo(Model* m, int tipo, float x, float z, Terreno* ter) {
		Enemigo e;
		e.setModelo(m);
		e.setTipo(tipo);
		e.setSpawn(glm::vec3(x, 0.0f, z));
		if (tipo == Enemigo::CONSTRUCT) {
			e.setEscalaBase(glm::vec3(2.5f));
			e.setOffsetY(0.0f);
			e.setAlto(4.6f);
			e.setRadio(1.6f);
			e.setVelocidad(12.0f);
			e.setAggro(55.0f);
			e.setRango(5.0f);
			e.setParar(4.0f);
			e.setDano(15);
			e.setCadenciaAtaque(1.2f);
		} else {
			e.setEscalaBase(glm::vec3(0.5f));
			e.setOffsetY(1.47f);
			e.setAlto(3.2f);
			e.setRadio(2.6f);
			e.setVelocidad(20.0f);
			e.setAggro(45.0f);
			e.setRango(6.0f);
			e.setParar(5.0f);
			e.setDano(6);
			e.setCadenciaAtaque(0.8f);
		}
		m->ignoreAABB = true;
		m->walkeable = false;
		enemigos.push_back(e);
		reiniciarEnemigo(enemigos.back(), ter);
	}
	void agregarObstaculo(const glm::vec3& mn, const glm::vec3& mx) {
		CbObstaculo o;
		o.mn = mn;
		o.mx = mx;
		obstaculos.push_back(o);
	}
	// obstaculo de edificio
	void agregarObstaculoModelo(Model* m, float rotY = 0.0f) {
		glm::vec3 t = *m->getTranslate();
		glm::vec3 s = *m->getScale();
		if (s.x == 0.0f && s.y == 0.0f && s.z == 0.0f) s = glm::vec3(1.0f);
		float cx = m->AABBsize.m_center.x * s.x, cy = m->AABBsize.m_center.y * s.y, cz = m->AABBsize.m_center.z * s.z;
		float hx = m->AABBsize.m_halfWidth * s.x, hy = m->AABBsize.m_halfHeight * s.y, hz = m->AABBsize.m_halfDepth * s.z;
		float a = glm::radians(rotY);
		float ca = cosf(a), sa = sinf(a);
		float wx = cx * ca + cz * sa, wz = -cx * sa + cz * ca;
		float ex = hx * fabsf(ca) + hz * fabsf(sa), ez = hx * fabsf(sa) + hz * fabsf(ca);
		glm::vec3 centro(t.x + wx, t.y + cy, t.z + wz);
		agregarObstaculo(centro - glm::vec3(ex, hy, ez), centro + glm::vec3(ex, hy, ez));
	}

	// zona sin enemigos
	void agregarZonaVedada(const glm::vec3& mn, const glm::vec3& mx) {
		CbObstaculo z;
		z.mn = mn;
		z.mx = mx;
		zonasVedadas.push_back(z);
	}
	void setObjetivosAereos(ObjetivoAereo* a) { aereos = a; }
	// dano al jugador
	void danoJugador(int d) { recibirDano(d); }
	// colision con paredes
	bool puntoEnObstaculo(const glm::vec3& p) const {
		for (size_t i = 0; i < obstaculos.size(); i++) {
			const CbObstaculo& o = obstaculos[i];
			if (p.x > o.mn.x && p.x < o.mx.x && p.y > o.mn.y && p.y < o.mx.y && p.z > o.mn.z && p.z < o.mx.z)
				return true;
		}
		return false;
	}
	// reaparecer enemigos
	void reaparecerAleatorio(Terreno* ter, const glm::vec3& jugador, float distMin) {
		for (size_t i = 0; i < enemigos.size(); i++) {
			Enemigo& e = enemigos[i];
			for (int intento = 0; intento < 400; intento++) {
				float x = ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f) * 140.0f;
				float z = ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f) * 140.0f;
				if (glm::length(glm::vec2(x - jugador.x, z - jugador.z)) < distMin) continue;
				float suelo = ter->Superficie(x, z);
				if (bloqueado(x, z, e.getRadio() + 1.5f, suelo, suelo + e.getAlto())) continue;
				if (enZonaVedada(x, z)) continue;
				bool pegado = false;
				for (size_t j = 0; j < i; j++)
					if (glm::length(glm::vec2(x - enemigos[j].getSpawn().x, z - enemigos[j].getSpawn().z)) < 12.0f) { pegado = true; break; }
				if (pegado) continue;
				e.setSpawn(glm::vec3(x, 0.0f, z));
				break;
			}
			reiniciarEnemigo(e, ter);
		}
	}

	int enemigosVivos() const {
		int n = 0;
		for (size_t i = 0; i < enemigos.size(); i++)
			if (enemigos[i].getEstado() == Enemigo::VIVO) n++;
		return n;
	}
	int getVida() const { return vida; }
	int getMunicion() const { return municion; }

	void reiniciar(Terreno* ter, Model* jugador) {
		vida = CB_VIDA_MAX;
		municion = CB_CARGADOR;
		reserva = CB_RESERVA_INICIAL;
		recargando = false;
		tCadencia = tDano = tImpacto = 0.0f;
		jugadorMuerto = false;
		reaparecerAleatorio(ter, spawnJugador, 70.0f);
		glm::vec3 p = spawnJugador;
		p.y = ter->Superficie(p.x, p.z);
		jugador->setTranslate(&p);
		jugador->setNextTranslate(&p);
		glm::vec3 quieto(0.0f);
		jugador->setVelocity(&quieto);
	}

	// actualizar combate
	void actualizar(float dt, Terreno* ter, Model* jugador) {
		if (!spawnGuardado) {
			spawnJugador = *jugador->getTranslate();
			spawnGuardado = true;
		}
		glm::vec3 jp = *jugador->getTranslate();
		if (tDano > 0.0f) tDano -= dt;
		if (tImpacto > 0.0f) tImpacto -= dt;
		if (tCadencia > 0.0f) tCadencia -= dt;
		arma->actualizar(dt);

		bool enter = KEYS[input.Enter];
		bool r = KEYS[input.R];
		bool enterNuevo = enter && !prevEnter;
		bool rNuevo = r && !prevR;
		prevEnter = enter;
		prevR = r;

		if (jugadorMuerto) {
			if (enterNuevo || rNuevo)
				reiniciar(ter, jugador);
			actualizarEnemigos(dt, ter, jp);
			return;
		}

		if (!minijuegoActivo) {
			if (recargando) {
				tRecarga -= dt;
				if (tRecarga <= 0.0f) {
					int n = CB_CARGADOR - municion;
					if (n > reserva) n = reserva;
					municion += n;
					reserva -= n;
					recargando = false;
				}
			} else {
				bool gatillo = KEYS[input.F] || cDelta.getLbtn();
				if (gatillo && tCadencia <= 0.0f) {
					if (municion > 0) disparar(jugador);
					else if (reserva > 0) iniciarRecarga();
				}
				if (rNuevo && municion < CB_CARGADOR && reserva > 0)
					iniciarRecarga();
			}
		}
		actualizarEnemigos(dt, ter, jp);
	}

	// dibujar pistola
	void dibujarArma(Model* jugador) {
		if (jugadorMuerto) return;
		float prog = 0.0f;
		if (recargando) {
			prog = 1.0f - tRecarga / CB_RECARGA;
			if (prog < 0.01f) prog = 0.01f;
			if (prog > 1.0f) prog = 1.0f;
		}
		arma->dibujar(cam, *jugador->getTranslate(), cam->getFirstPerson(), prog);
	}

	// dibujar HUD
	void dibujar() {
		if (SCR_WIDTH != wPrev || SCR_HEIGHT != hPrev)
			crearTextos();
		float W = (float)SCR_WIDTH, H = (float)SCR_HEIGHT;
		setDepthTest(false);

		// vida
		lienzo->rect(HK_GRIS, 20.0f, H - 98.0f, 300.0f, 78.0f);
		lienzo->rect(HK_FONDO, 22.0f, H - 96.0f, 296.0f, 74.0f);
		lienzo->rect(HK_GRIS, 30.0f, H - 60.0f, 280.0f, 26.0f);
		lienzo->rect(HK_FONDO, 32.0f, H - 58.0f, 276.0f, 22.0f);
		float f = (float)vida / (float)CB_VIDA_MAX;
		int colVida = f > 0.5f ? HK_VERDE : (f > 0.25f ? HK_MAGENTA : HK_ROJO);
		if (vida > 0)
			lienzo->rect(colVida, 32.0f, H - 58.0f, 276.0f * f, 22.0f);
		setTexto(tVida, uVida, L"VIDA " + std::to_wstring(vida));
		tVida->Draw();

		// municion
		lienzo->rect(HK_GRIS, W - 320.0f, H - 98.0f, 300.0f, 78.0f);
		lienzo->rect(HK_FONDO, W - 318.0f, H - 96.0f, 296.0f, 74.0f);
		float x0 = W - 308.0f;
		if (recargando) {
			float p = 1.0f - tRecarga / CB_RECARGA;
			if (p < 0.0f) p = 0.0f;
			if (p > 1.0f) p = 1.0f;
			lienzo->rect(HK_GRIS, x0 - 2.0f, H - 60.0f, 280.0f, 26.0f);
			lienzo->rect(HK_FONDO, x0, H - 58.0f, 276.0f, 22.0f);
			lienzo->rect(HK_BLANCO, x0, H - 58.0f, 276.0f * p, 22.0f);
		} else {
			float ancho = 276.0f / (float)CB_CARGADOR;
			for (int i = 0; i < CB_CARGADOR; i++)
				lienzo->rect(i < municion ? HK_CYAN : HK_GRIS, x0 + ancho * i, H - 58.0f, ancho - 4.0f, 22.0f);
		}
		setTexto(tMun, uMun, L"MUNICION " + std::to_wstring(municion) + L" / " + std::to_wstring(reserva));
		tMun->Draw();

		if (!jugadorMuerto)
			tAyuda->Draw();

		// enemigos restantes
		setTexto(tEnem, uEnem, L"ENEMIGOS " + std::to_wstring(enemigosVivos()));
		tEnem->Draw();

		if (!jugadorMuerto) {
			// mira
			float cx = W * 0.5f, cy = H * 0.5f;
			lienzo->rect(HK_CYAN, cx - 1.5f, cy - 15.0f, 3.0f, 9.0f);
			lienzo->rect(HK_CYAN, cx - 1.5f, cy + 6.0f, 3.0f, 9.0f);
			lienzo->rect(HK_CYAN, cx - 15.0f, cy - 1.5f, 9.0f, 3.0f);
			lienzo->rect(HK_CYAN, cx + 6.0f, cy - 1.5f, 9.0f, 3.0f);
			// marcador de impacto
			if (tImpacto > 0.0f) {
				int c = impactoMortal ? HK_ROJO : HK_BLANCO;
				lienzo->rect(c, cx - 22.0f, cy - 2.0f, 44.0f, 4.0f);
				lienzo->rect(c, cx - 2.0f, cy - 22.0f, 4.0f, 44.0f);
			}
			// aviso de recarga
			if (recargando) {
				setTexto(tInfo, uInfo, L"RECARGANDO...");
				tInfo->Draw();
			} else if (municion == 0 && reserva == 0) {
				setTexto(tInfo, uInfo, L"SIN MUNICION");
				tInfo->Draw();
			}
		}

		// pantalla de dano y muerte
		float g = jugadorMuerto ? 40.0f : (tDano > 0.0f ? 18.0f : 0.0f);
		if (g > 0.0f) {
			lienzo->rect(HK_ROJO, 0.0f, 0.0f, W, g);
			lienzo->rect(HK_ROJO, 0.0f, H - g, W, g);
			lienzo->rect(HK_ROJO, 0.0f, 0.0f, g, H);
			lienzo->rect(HK_ROJO, W - g, 0.0f, g, H);
		}
		if (jugadorMuerto) {
			lienzo->rect(HK_ROJO, W * 0.5f - 160.0f, H * 0.5f - 80.0f, 320.0f, 140.0f);
			lienzo->rect(HK_FONDO, W * 0.5f - 156.0f, H * 0.5f - 76.0f, 312.0f, 132.0f);
			tMuerto1->Draw();
			tMuerto2->Draw();
		}
		setDepthTest(true);
	}
};

#endif
