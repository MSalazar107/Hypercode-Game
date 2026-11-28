#ifndef VICTORIA_H
#define VICTORIA_H
// Pantalla de victoria
#include <string>
#include "Hackeo.h"
#include "Texto.h"
#include "InputDevices/KeyboardInput.h"

class PantallaVictoria {
private:
	Lienzo* lienzo;
	Texto* tTitulo = NULL;
	Texto* tMision = NULL;
	Texto* tHistoria = NULL;
	Texto* tResumen = NULL;
	Texto* tSalir = NULL;
	bool visible = false;
	bool prevEnter = true;
	int floppies = 0;
	float segundos = 0.0f;
	unsigned int wPrev = 0, hPrev = 0;

	// ancho de texto
	static float ancho(const std::wstring& t, float escala) { return (float)t.size() * 33.3f * escala; }

	void borrarTextos() {
		delete tTitulo;   tTitulo = NULL;
		delete tMision;   tMision = NULL;
		delete tHistoria; tHistoria = NULL;
		delete tResumen;  tResumen = NULL;
		delete tSalir;    tSalir = NULL;
	}
	Texto* centrado(const std::wstring& t, float y, float escala) {
		float x = (float)SCR_WIDTH * 0.5f - ancho(t, escala) * 0.5f;
		return lienzo->texto(t, x, y, escala);
	}
	void crearTextos() {
		borrarTextos();
		float H = (float)SCR_HEIGHT;
		int mins = (int)(segundos / 60.0f), seg = (int)segundos % 60;
		std::wstring tiempo = std::to_wstring(mins) + L":" + (seg < 10 ? L"0" : L"") + std::to_wstring(seg);
		std::wstring resumen = L"FLOPPIES " + std::to_wstring(floppies) + L" / 3     TIEMPO " + tiempo;
		float y0 = H * 0.5f - 130.0f;
		tTitulo = centrado(L"JUEGO TERMINADO", y0, 0.75f);
		tMision = centrado(L"HYPERCODE: MISION COMPLETADA", y0 + 85.0f, 0.38f);
		tHistoria = centrado(L"Dash recupero la consciencia secuestrada", y0 + 130.0f, 0.28f);
		tResumen = centrado(resumen, y0 + 175.0f, 0.34f);
		tSalir = centrado(L"ENTER: salir del juego", y0 + 235.0f, 0.30f);
		wPrev = SCR_WIDTH;
		hPrev = SCR_HEIGHT;
	}

public:
	PantallaVictoria(Camera* cam) {
		lienzo = new Lienzo(cam);
		lienzo->setEscala(1.0f);
		lienzo->setOrigen(0.0f, 0.0f);
	}
	~PantallaVictoria() {
		borrarTextos();
		delete lienzo;
	}

	// Get/Set
	bool estaVisible() const { return visible; }
	int getFloppies() const { return floppies; }
	float getSegundos() const { return segundos; }

	// mostrar pantalla
	void mostrar(int floppiesJuntados, float segundosJugados) {
		floppies = floppiesJuntados;
		segundos = segundosJugados;
		visible = true;
		prevEnter = KEYS[input.Enter];
		crearTextos();
	}
	// actualizar
	bool actualizar() {
		if (!visible) return false;
		if (SCR_WIDTH != wPrev || SCR_HEIGHT != hPrev)
			crearTextos();
		bool enter = KEYS[input.Enter];
		bool pulsado = enter && !prevEnter;
		prevEnter = enter;
		return pulsado;
	}
	void dibujar() {
		if (!visible) return;
		float W = (float)SCR_WIDTH, H = (float)SCR_HEIGHT;
		float pw = 640.0f, ph = 330.0f;
		float px = W * 0.5f - pw * 0.5f, py = H * 0.5f - 150.0f;
		setDepthTest(false);
		lienzo->rect(HK_VERDE, px - 5.0f, py - 5.0f, pw + 10.0f, ph + 10.0f);
		lienzo->rect(HK_FONDO, px, py, pw, ph);
		lienzo->rect(HK_CYAN, px + 30.0f, py + 80.0f, pw - 60.0f, 3.0f);
		lienzo->rect(HK_CYAN, px + 30.0f, py + 285.0f, pw - 60.0f, 3.0f);
		if (tTitulo) tTitulo->Draw();
		if (tMision) tMision->Draw();
		if (tHistoria) tHistoria->Draw();
		if (tResumen) tResumen->Draw();
		if (tSalir) tSalir->Draw();
		setDepthTest(true);
	}
};

#endif
