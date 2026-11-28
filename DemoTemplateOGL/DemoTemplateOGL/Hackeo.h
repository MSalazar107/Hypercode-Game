#ifndef HACKEO_H
#define HACKEO_H
// Hackeo: minijuegos de terminales
#include <vector>
#include <string>
#include <cstdlib>
#include <cmath>
#include <time.h>
#include "Base/Utilities.h"
#include "Base/camera.h"
#include "InputDevices/KeyboardInput.h"
#include "Billboard2D.h"
#include "Texto.h"

static inline float hkMin(float a, float b) { return a < b ? a : b; }
static inline float hkMax(float a, float b) { return a > b ? a : b; }
static inline float hkClamp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float hkRand01() { return (float)rand() / (float)RAND_MAX; }

// tamano virtual del panel
static const float HK_VW = 640.0f;
static const float HK_VH = 400.0f;

enum HkColor { HK_FONDO, HK_CYAN, HK_MAGENTA, HK_VERDE, HK_ROJO, HK_BLANCO, HK_GRIS, HK_CIRC_CYAN, HK_CIRC_VERDE, HK_N };

// Lienzo
class Lienzo {
private:
	Camera* cam;
	Billboard2D* quads[HK_N];
	float s = 1.0f, ox = 0.0f, oy = 0.0f;

public:
	// Get/Set
	float getEscala() const { return s; }
	float getOrigenX() const { return ox; }
	float getOrigenY() const { return oy; }
	void setEscala(float v) { s = v; }
	void setOrigen(float x, float y) { ox = x; oy = y; }
	Camera* getCamara() const { return cam; }

	Lienzo(Camera* c) : cam(c) {
		const wchar_t* archivos[HK_N] = {
			L"billboards/hack_fondo.png", L"billboards/hack_cyan.png", L"billboards/hack_magenta.png",
			L"billboards/hack_verde.png", L"billboards/hack_rojo.png", L"billboards/hack_blanco.png",
			L"billboards/hack_gris.png", L"billboards/hack_circ_cyan.png", L"billboards/hack_circ_verde.png"
		};
		for (int i = 0; i < HK_N; i++)
			quads[i] = new Billboard2D((WCHAR*)archivos[i], 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, cam);
		actualizar();
	}
	~Lienzo() {
		for (int i = 0; i < HK_N; i++)
			delete quads[i];
	}

	// ajustar a la ventana
	void actualizar() {
		s = hkClamp(hkMin(SCR_WIDTH / 720.0f, SCR_HEIGHT / 480.0f), 0.5f, 2.0f);
		ox = ((float)SCR_WIDTH - HK_VW * s) * 0.5f;
		oy = ((float)SCR_HEIGHT - HK_VH * s) * 0.5f;
	}

	// rectangulo
	void rect(int c, float x, float y, float w, float h) {
		glm::vec3 pos(ox + (x + w * 0.5f) * s, oy + (y + h * 0.5f) * s, 0.0f);
		glm::vec3 esc(w * s, h * s, 0.0f);
		quads[c]->setTranslate(&pos);
		quads[c]->setScale(&esc);
		quads[c]->Draw();
	}
	void circulo(int c, float cx, float cy, float r) {
		rect(c, cx - r, cy - r, r * 2.0f, r * 2.0f);
	}
	// texto
	Texto* texto(const std::wstring& t, float x, float y, float escala) {
		std::wstring tmp = t;
		return new Texto(tmp, escala * s, 0.0f, ox + x * s, oy + y * s, 0.0f, cam);
	}
};

// Base de minijuegos
class Minijuego {
public:
	enum Estado { ACTIVO, GANADO, FALLADO };

	virtual ~Minijuego() { limpiarTextos(); }

	// Get/Set
	Estado getEstado() const { return estado; }
	bool estaActivo() const { return estado == ACTIVO; }
	bool fueGanado() const { return estado == GANADO; }

	// actualizar minijuego
	void tick(float dt, Lienzo& L) {
		if (SCR_WIDTH != wPrev || SCR_HEIGHT != hPrev) {
			L.actualizar();
			limpiarTextos();
			crearTextos(L);
			wPrev = SCR_WIDTH;
			hPrev = SCR_HEIGHT;
		}
		actualizar(dt, L);
	}
	void dibujarTodo(Lienzo& L) {
		dibujar(L);
		for (size_t i = 0; i < textos.size(); i++)
			textos[i]->Draw();
	}

protected:
	Estado estado = ACTIVO;
	std::vector<Texto*> textos;
	unsigned int wPrev = 0, hPrev = 0;

	void setEstado(Estado e) { estado = e; }

	virtual void crearTextos(Lienzo& L) = 0;
	virtual void actualizar(float dt, Lienzo& L) = 0;
	virtual void dibujar(Lienzo& L) = 0;

	void limpiarTextos() {
		for (size_t i = 0; i < textos.size(); i++)
			delete textos[i];
		textos.clear();
	}
	// tecla recien presionada
	static bool presionada(int tecla, bool& prev) {
		bool ahora = KEYS[tecla];
		bool r = ahora && !prev;
		prev = ahora;
		return r;
	}
	static void marco(Lienzo& L) {
		L.rect(HK_CYAN, -3.0f, -3.0f, HK_VW + 6.0f, HK_VH + 6.0f);
		L.rect(HK_FONDO, 0.0f, 0.0f, HK_VW, HK_VH);
		L.rect(HK_CYAN, 0.0f, 48.0f, HK_VW, 2.0f);
	}
	static void dibujaVidas(Lienzo& L, int vidas) {
		for (int i = 0; i < 3; i++)
			L.rect(i < vidas ? HK_VERDE : HK_GRIS, 540.0f + i * 28.0f, 14.0f, 20.0f, 20.0f);
	}
	// cambiar texto
	void setTexto(size_t idx, const std::wstring& t) {
		if (idx >= textos.size()) return;
		std::wstring tmp = t;
		textos[idx]->initTexto(tmp);
	}
};

// Minijuego 1: barra de sincronia
class BarraSincronia : public Minijuego {
	float cursor = 0.0f, dir = 1.0f, vel = 0.8f;
	float zonaIni = 0.4f, zonaAnc = 0.20f;
	int aciertos = 0, vidas = 3;
	bool prevEsp = false;
	float flash = 0.0f;
	bool flashOk = true;

	void nuevaZona() {
		zonaIni = 0.05f + hkRand01() * (1.0f - zonaAnc - 0.10f);
	}
	std::wstring txtAciertos() { return L"Aciertos: " + std::to_wstring(aciertos) + L"/3"; }
public:
	BarraSincronia() {
		prevEsp = KEYS[input.Space];
		nuevaZona();
	}
protected:
	void crearTextos(Lienzo& L) override {
		textos.push_back(L.texto(L"HACKEO: SINCRONIA", 20.0f, 6.0f, 0.40f));
		textos.push_back(L.texto(L"ESPACIO: detener el cursor en la zona verde", 20.0f, 66.0f, 0.30f));
		textos.push_back(L.texto(L"ESC: salir", 20.0f, 100.0f, 0.30f));
		textos.push_back(L.texto(txtAciertos(), 60.0f, 290.0f, 0.35f));
	}
	void actualizar(float dt, Lienzo& L) override {
		if (estado != ACTIVO) return;
		cursor += dir * vel * dt;
		if (cursor > 1.0f) { cursor = 1.0f; dir = -1.0f; }
		if (cursor < 0.0f) { cursor = 0.0f; dir = 1.0f; }
		if (flash > 0.0f) flash -= dt;
		if (presionada(input.Space, prevEsp)) {
			bool ok = cursor >= zonaIni && cursor <= zonaIni + zonaAnc;
			flash = 0.3f;
			flashOk = ok;
			if (ok) {
				aciertos++;
				if (aciertos >= 3) { setEstado(GANADO); return; }
				vel *= 1.3f;
				zonaAnc *= 0.8f;
				nuevaZona();
				setTexto(3, txtAciertos());
			} else {
				vidas--;
				if (vidas <= 0) setEstado(FALLADO);
			}
		}
	}
	void dibujar(Lienzo& L) override {
		marco(L);
		dibujaVidas(L, vidas);
		const float bx = 60.0f, by = 190.0f, bw = 520.0f, bh = 36.0f;
		L.rect(HK_GRIS, bx, by, bw, bh);
		L.rect(HK_VERDE, bx + zonaIni * bw, by, zonaAnc * bw, bh);
		int c = flash > 0.0f ? (flashOk ? HK_BLANCO : HK_ROJO) : HK_CYAN;
		L.rect(c, bx + cursor * bw - 4.0f, by - 10.0f, 8.0f, bh + 20.0f);
	}
};

// Minijuego 2: secuencia de nodos
class SecuenciaNodos : public Minijuego {
	enum Fase { PAUSA, MOSTRAR, ENTRADA };
	Fase fase = PAUSA;
	std::vector<int> seq;
	float t = 0.0f, flash = 0.0f;
	int pos = 0, vidas = 3, encendido = -1, flashNodo = -1;
	bool prev[4] = { false, false, false, false };
	int ultimoMsg = -2;
	// direcciones
	int teclas[4];
	float nx[4] = { 320.0f, 400.0f, 320.0f, 240.0f };
	float ny[4] = { 150.0f, 225.0f, 300.0f, 225.0f };
	int colores[4] = { HK_CYAN, HK_MAGENTA, HK_VERDE, HK_ROJO };
	static const int LARGO = 5;
	static const int TAM = 64;

	std::wstring txtEstado() {
		if (fase == ENTRADA) return L"Tu turno: " + std::to_wstring(pos) + L"/" + std::to_wstring((int)seq.size());
		return L"Observa la secuencia...";
	}
public:
	SecuenciaNodos() {
		teclas[0] = input.Up; teclas[1] = input.Right; teclas[2] = input.Down; teclas[3] = input.Left;
		for (int i = 0; i < LARGO; i++)
			seq.push_back(rand() % 4);
		for (int k = 0; k < 4; k++)
			prev[k] = KEYS[teclas[k]];
	}
protected:
	void crearTextos(Lienzo& L) override {
		textos.push_back(L.texto(L"HACKEO: SECUENCIA", 20.0f, 6.0f, 0.40f));
		textos.push_back(L.texto(L"Memoriza el orden y repitelo con las flechas", 20.0f, 66.0f, 0.30f));
		textos.push_back(L.texto(L"ESC: salir", 20.0f, 100.0f, 0.30f));
		textos.push_back(L.texto(txtEstado(), 220.0f, 350.0f, 0.35f));
	}
	void actualizar(float dt, Lienzo& L) override {
		if (estado != ACTIVO) return;
		if (flash > 0.0f) flash -= dt;
		const float PAUSA_T = 1.0f, SLOT = 0.85f, LUZ = 0.55f;
		if (fase == PAUSA) {
			encendido = -1;
			for (int k = 0; k < 4; k++) prev[k] = KEYS[teclas[k]];
			t += dt;
			if (t >= PAUSA_T) { fase = MOSTRAR; t = 0.0f; }
		} else if (fase == MOSTRAR) {
			for (int k = 0; k < 4; k++) prev[k] = KEYS[teclas[k]];
			t += dt;
			int idx = (int)(t / SLOT);
			float dentro = t - idx * SLOT;
			encendido = (idx < (int)seq.size() && dentro < LUZ) ? seq[idx] : -1;
			if (t >= seq.size() * SLOT) {
				fase = ENTRADA;
				pos = 0;
				encendido = -1;
			}
		} else {
			for (int k = 0; k < 4; k++) {
				if (!presionada(teclas[k], prev[k])) continue;
				flashNodo = k;
				flash = 0.25f;
				if (k == seq[pos]) {
					pos++;
					if (pos >= (int)seq.size()) { setEstado(GANADO); return; }
				} else {
					vidas--;
					if (vidas <= 0) { setEstado(FALLADO); return; }
					fase = PAUSA; t = 0.0f; pos = 0;
				}
				break;
			}
		}
		int msg = (fase == ENTRADA) ? pos : -1;
		if (msg != ultimoMsg) {
			ultimoMsg = msg;
			setTexto(3, txtEstado());
		}
	}
	void dibujar(Lienzo& L) override {
		marco(L);
		dibujaVidas(L, vidas);
		for (int k = 0; k < 4; k++) {
			float x = nx[k] - TAM * 0.5f, y = ny[k] - TAM * 0.5f;
			L.rect(HK_GRIS, x, y, (float)TAM, (float)TAM);
			bool lit = (encendido == k) || (flash > 0.0f && flashNodo == k);
			if (lit)
				L.rect(colores[k], x - 4.0f, y - 4.0f, TAM + 8.0f, TAM + 8.0f);
		}
		// progreso
		for (int i = 0; i < (int)seq.size(); i++)
			L.rect((fase == ENTRADA && i < pos) ? HK_VERDE : HK_GRIS, 262.0f + i * 24.0f, 335.0f, 16.0f, 8.0f);
	}
};

// Minijuego 3: circulo guiado
class CirculoGuiado : public Minijuego {
	struct R { float x, y, w, h; };
	// arena
	static constexpr float AX = 40.0f, AY = 110.0f, AW = 560.0f, AH = 240.0f;
	static constexpr float RADIO = 10.0f;
	std::vector<R> muros;
	float hx[3] = { 180.0f, 300.0f, 412.0f };
	float hfase[3] = { 0.0f, 2.1f, 4.2f };
	float px, py, t = 0.0f;
	float tiempoMax = 45.0f;
	int vidas = 3, segPrev = -1;
	const float velocidad = 150.0f;
	const float tx = 535.0f, ty = 120.0f;

	static bool circRect(float cx, float cy, float r, const R& m) {
		float qx = hkClamp(cx, m.x, m.x + m.w);
		float qy = hkClamp(cy, m.y, m.y + m.h);
		float dx = cx - qx, dy = cy - qy;
		return dx * dx + dy * dy < r * r;
	}
	bool chocaMuro(float cx, float cy) {
		for (size_t i = 0; i < muros.size(); i++)
			if (circRect(cx, cy, RADIO, muros[i])) return true;
		return false;
	}
	float hazardY(int i) { return AH * 0.5f + 90.0f * std::sin(t * 2.2f + hfase[i]); }
	void reinicia() { px = 28.0f; py = 120.0f; }
	std::wstring txtTiempo() { return L"Tiempo: " + std::to_wstring((int)std::ceil(tiempoMax - t)); }
public:
	CirculoGuiado() {
		reinicia();
		muros.push_back({ 110.0f, 0.0f, 18.0f, 150.0f });
		muros.push_back({ 230.0f, 90.0f, 18.0f, 150.0f });
		muros.push_back({ 350.0f, 0.0f, 18.0f, 150.0f });
		muros.push_back({ 450.0f, 90.0f, 18.0f, 150.0f });
	}
protected:
	void crearTextos(Lienzo& L) override {
		textos.push_back(L.texto(L"HACKEO: CIRCUITO", 20.0f, 6.0f, 0.40f));
		textos.push_back(L.texto(L"Guia el circulo al punto verde. Evita lo rojo", 20.0f, 58.0f, 0.30f));
		textos.push_back(L.texto(L"WASD o flechas para mover. ESC: salir", 20.0f, 84.0f, 0.30f));
		textos.push_back(L.texto(txtTiempo(), 20.0f, 360.0f, 0.35f));
	}
	void actualizar(float dt, Lienzo& L) override {
		if (estado != ACTIVO) return;
		t += dt;
		if (t >= tiempoMax) { setEstado(FALLADO); return; }
		int seg = (int)std::ceil(tiempoMax - t);
		if (seg != segPrev) { segPrev = seg; setTexto(3, txtTiempo()); }

		float dx = 0.0f, dy = 0.0f;
		if (KEYS[input.D] || KEYS[input.Right]) dx += 1.0f;
		if (KEYS[input.A] || KEYS[input.Left]) dx -= 1.0f;
		if (KEYS[input.S] || KEYS[input.Down]) dy += 1.0f;
		if (KEYS[input.W] || KEYS[input.Up]) dy -= 1.0f;
		if (dx != 0.0f && dy != 0.0f) { dx *= 0.7071f; dy *= 0.7071f; }
		// movimiento por eje
		float nx = hkClamp(px + dx * velocidad * dt, RADIO, AW - RADIO);
		if (!chocaMuro(nx, py)) px = nx;
		float ny = hkClamp(py + dy * velocidad * dt, RADIO, AH - RADIO);
		if (!chocaMuro(px, ny)) py = ny;

		// obstaculos moviles
		for (int i = 0; i < 3; i++) {
			R h = { hx[i] - 11.0f, hazardY(i) - 11.0f, 22.0f, 22.0f };
			if (circRect(px, py, RADIO, h)) {
				vidas--;
				if (vidas <= 0) { setEstado(FALLADO); return; }
				reinicia();
				break;
			}
		}
		float ddx = px - tx, ddy = py - ty;
		if (ddx * ddx + ddy * ddy < (RADIO + 14.0f) * (RADIO + 14.0f))
			setEstado(GANADO);
	}
	void dibujar(Lienzo& L) override {
		marco(L);
		dibujaVidas(L, vidas);
		L.rect(HK_CYAN, AX - 2.0f, AY - 2.0f, AW + 4.0f, AH + 4.0f);
		L.rect(HK_FONDO, AX, AY, AW, AH);
		for (size_t i = 0; i < muros.size(); i++)
			L.rect(HK_MAGENTA, AX + muros[i].x, AY + muros[i].y, muros[i].w, muros[i].h);
		for (int i = 0; i < 3; i++)
			L.rect(HK_ROJO, AX + hx[i] - 11.0f, AY + hazardY(i) - 11.0f, 22.0f, 22.0f);
		float pulso = 14.0f + 2.0f * std::sin(t * 6.0f);
		L.circulo(HK_CIRC_VERDE, AX + tx, AY + ty, pulso);
		L.circulo(HK_CIRC_CYAN, AX + px, AY + py, RADIO);
		// barra de tiempo
		L.rect(HK_GRIS, 200.0f, 366.0f, 400.0f, 8.0f);
		L.rect(HK_CYAN, 200.0f, 366.0f, 400.0f * hkClamp(1.0f - t / tiempoMax, 0.0f, 1.0f), 8.0f);
	}
};

// Administrador de minijuegos
class Hackeo {
public:
	enum Resultado { NINGUNO, VICTORIA, DERROTA, CANCELADO };
private:
	Lienzo* lienzo;
	Minijuego* actual = NULL;
	Texto* mensaje = NULL;
	float espera = 0.0f;
	Resultado resultadoFinal = NINGUNO;
	void cerrar() {
		delete actual; actual = NULL;
		delete mensaje; mensaje = NULL;
		espera = 0.0f;
		resultadoFinal = NINGUNO;
	}
public:
	Hackeo(Camera* cam) {
		srand((unsigned int)time(NULL));
		lienzo = new Lienzo(cam);
	}
	~Hackeo() {
		cerrar();
		delete lienzo;
	}
	bool activo() const { return actual != NULL; }

	// tipo de minijuego
	void iniciar(int tipo) {
		cerrar();
		if (tipo == 1) actual = new SecuenciaNodos();
		else if (tipo == 2) actual = new CirculoGuiado();
		else actual = new BarraSincronia();
	}
	// actualizar y reportar resultado
	Resultado actualizar(float dt) {
		if (actual == NULL) return NINGUNO;
		if (resultadoFinal == NINGUNO) {
			if (KEYS[input.Escape]) {
				KEYS[input.Escape] = false;
				cerrar();
				return CANCELADO;
			}
			actual->tick(dt, *lienzo);
			if (!actual->estaActivo()) {
				bool ok = actual->fueGanado();
				resultadoFinal = ok ? VICTORIA : DERROTA;
				mensaje = lienzo->texto(ok ? L"ACCESO CONCEDIDO" : L"ACCESO DENEGADO", 200.0f, 175.0f, 0.45f);
				espera = 1.3f;
			}
		} else {
			espera -= dt;
			if (espera <= 0.0f) {
				Resultado r = resultadoFinal;
				cerrar();
				return r;
			}
		}
		return NINGUNO;
	}
	void dibujar() {
		if (actual == NULL) return;
		setDepthTest(false);
		actual->dibujarTodo(*lienzo);
		if (resultadoFinal != NINGUNO && mensaje != NULL) {
			int c = (resultadoFinal == VICTORIA) ? HK_VERDE : HK_ROJO;
			lienzo->rect(c, 160.0f, 150.0f, 320.0f, 100.0f);
			lienzo->rect(HK_FONDO, 164.0f, 154.0f, 312.0f, 92.0f);
			mensaje->Draw();
		}
		setDepthTest(true);
	}
};

#endif
