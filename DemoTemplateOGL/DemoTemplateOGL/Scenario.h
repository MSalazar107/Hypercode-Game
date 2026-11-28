#ifndef GRAPHICSRR_H
#define GRAPHICSRR_H

#ifdef _WIN32 
#include <windows.h>
#include <windowsx.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include "Base/camera.h"
#include "Base/Billboard.h"
#include "Base/BillboardAnimation.h"
#include <iostream>
#include "Base/Scene.h"
#include "Texto.h"
#include "Billboard2D.h"
#include "spritesec.h"
#include "CollitionBox.h"
#include "Hackeo.h"
#include "MuroCircuito.h"
#include "Combate.h"
#include "ServerBox.h"
#include "Plataformas.h"
#include "Clima.h"
#include "Drones.h"
#include "Victoria.h"

// minijuego activo
extern bool minijuegoActivo;
// juego terminado
extern bool juegoTerminado;

class Scenario : public Scene {
private:
	SkyDome* sky;
	Terreno* terreno;
	std::vector<Billboard*> billBoard;
	std::vector<BillboardAnimation*> billBoardAnim;
	std::vector<Billboard2D*> billBoard2D;
	std::vector<spritesec*> spriteSec;
	std::vector<Model*> ourModel;
	Model* camara;
	// combate
	Combate* combate = nullptr;
	// Server Box
	std::vector<ServerBox*> serverBoxes;
	bool prevInteract = false;
	void initServerBoxes(Camera* cam);
	void updateServerBox();
	void alSalirDeServerBox(int idx);
	void iniciarEventoClima();
	void terminarEventoClima();
	// clima, plataformas y drones
	Clima* clima = nullptr;
	Plataformas* escalera = nullptr;
	Drones* drones = nullptr;
	std::vector<Soporte> pisosAereos;
	float soporteYPrevia = 0.0f;
	bool soporteYInit = false;
	void aplicarSoportes();
	// hackeo
	Hackeo* hackeo = nullptr;
	int hackeoActual = -1;
	Texto* avisoTerminal = nullptr;
	std::wstring avisoActual;
	void setAviso(const std::wstring& t);
	// objetivo en pantalla
	Texto* objetivoTexto = nullptr;
	std::wstring objetivoActual;
	void setObjetivo(const std::wstring& t);
	// progreso del nivel
	int floppies = 0;
	int salidasDeSuelo = 0;
	int cajaActiva = -1;
	bool puertaMuroAbierta = false;
	bool nivelCompleto = false;
	PantallaVictoria* victoria = NULL;
	float tiempoJuego = 0.0f;
	bool estabaMuerto = false;
	Texto* floppyTexto = nullptr;
	std::wstring floppyActual;
	void setFloppyTexto(int n);
	float tBanner = 0.0f;
	std::wstring bannerTexto;
	// muro y puerta
	std::vector<Model*> muros;
	Model* gateVisual = nullptr;
	Model* gateCol = nullptr;
	glm::vec3 gateColBase = glm::vec3(0.0f);
	glm::vec3 gateReaderPos = glm::vec3(0.0f);
	float gateOffset = 0.0f, gateTarget = 0.0f;
	float gateOpenHeight = 0.0f;
	void initMuro(Camera* cam);
	void updateGate();
	// animaciones de Dash
	enum DashAnim { DASH_IDLE = 0, DASH_WALK = 1, DASH_JUMP = 2, DASH_RUN = 3, DASH_FALL = 4 };
	int dashAnim = -1;
	glm::vec3 dashPrevPos = glm::vec3(0.0f);
	bool dashPrevInit = false;
	int dashStillFrames = 0;
	void initDashAnimations(Model* player);
	void updateDashAnimation();
	Water* water;
	Water* lago = NULL;
	glm::vec3 lagoPos = glm::vec3(0.0f);
	float angulo;
	float animacion = 0;
	float animacionSprite = 0;
	std::vector<Texto*> ourText;
public:
	Scenario(Camera *cam);
	Scenario(Model *camIni);
	void InitGraph(Model *main);

	void inicializaBillboards();

	// render
	Scene* Render();

	std::vector<Model*> *getLoadedModels();
	std::vector<Billboard*> *getLoadedBillboards();
	std::vector<BillboardAnimation*> *getLoadedBillboardsAnimation();
	std::vector<Billboard2D*> *getLoadedBillboards2D();
	std::vector<spritesec*> *getLoadedSpriteSec();
	std::vector<Texto*> *getLoadedText();
	Model* getMainModel();
	void setMainModel(Model* mainModel);
	float getAngulo();
	void setAngulo(float angulo);
	SkyDome* getSky();
	Terreno* getTerreno();
	int update() override;
    ~Scenario();
};

#endif