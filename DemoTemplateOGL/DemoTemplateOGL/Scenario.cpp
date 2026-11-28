#include "Scenario.h"
#include "InputDevices/KeyboardInput.h"
#include <ctime>
#include <algorithm>

bool minijuegoActivo = false;
bool jugadorMuerto = false;
bool juegoTerminado = false;

// minijuego por terminal
static const int HACK_EXTERIOR = 0;
static const int HACK_INTERIOR = 1;
// muro perimetral
static const float MURO_HALF = 160.0f;
static const float MURO_GROSOR = 6.0f;
static const float MURO_ALTO = 40.0f;
static const float PUERTA_ANCHO = 24.0f;
static const float PUERTA_ALTO = 24.0f;
// posicion de Server Box
static const float SB_A_X = 0.0f,    SB_A_Z = -100.0f;
static const float SB_B_X = 122.0f,  SB_B_Z = -70.0f;
static const float SB_C_X = -75.0f,  SB_C_Z = 5.0f;
static const float SB_C_ALTURA = 42.0f;
// inundacion
static const float CLIMA_NIVEL_BASE = -4.0f;
static const float CLIMA_NIVEL_MAX = 17.0f;
// inicio de Dash
static const glm::vec3 INICIO_DASH(5.0f, 0.0f, -5.0f);
static const float DIST_MIN_ENEMIGOS = 70.0f;
// lago
static const float LAGO_MEDIO = 28.0f;

// edificios
struct EdificioDef { const char* archivo; float x, z, rotY; };
static const EdificioDef EDIFICIOS[] = {
	{ "models/building1/tron_building_1.glb", -100.0f, -110.0f,   0.0f },
	{ "models/building2/tron_building_2.glb",  105.0f, -120.0f,  90.0f },
	{ "models/building3/tron_building_3.glb", -105.0f,   20.0f,  90.0f },
	{ "models/building1/tron_building_1.glb",  110.0f,   35.0f,  90.0f },
	{ "models/building2/tron_building_2.glb",  -70.0f,  110.0f,   0.0f },
	{ "models/building3/tron_building_3.glb",   80.0f,  115.0f, 180.0f },
	{ "models/building2/tron_building_2.glb",  -60.0f,  -40.0f,  90.0f },
	{ "models/building3/tron_building_3.glb",   70.0f,  -65.0f,   0.0f }
};
// huella de edificios
static std::vector<glm::vec4> g_huellas;
static glm::vec4 huellaEdificio(Model* m, float rotY) {
	glm::vec3 t = *m->getTranslate();
	float c = fabsf(cosf(glm::radians(rotY))), sn = fabsf(sinf(glm::radians(rotY)));
	float hx = m->AABBsize.m_halfWidth * c + m->AABBsize.m_halfDepth * sn;
	float hz = m->AABBsize.m_halfWidth * sn + m->AABBsize.m_halfDepth * c;
	return glm::vec4(t.x - hx, t.z - hz, t.x + hx, t.z + hz);
}

// buscar sitio del lago
static glm::vec3 buscarLago(Terreno* ter, const std::vector<ServerBox*>& cajas) {
	const float M = LAGO_MEDIO;
	glm::vec3 mejor(-40.0f, 3.0f, -45.0f);
	float mejorPunt = -1.0f;
	for (float cx = -112.0f; cx <= 112.0f; cx += 4.0f) {
		for (float cz = -112.0f; cz <= 112.0f; cz += 4.0f) {
			float dInicio = glm::length(glm::vec2(cx - INICIO_DASH.x, cz - INICIO_DASH.z));
			if (dInicio < 40.0f || dInicio > 105.0f) continue;
			if (fabsf(cx) < M + 14.0f && cz > 20.0f) continue;
			bool mal = false;
			for (size_t i = 0; i < cajas.size() && !mal; i++) {
				const glm::vec3& b = cajas[i]->getBase();
				if (fabsf(cx - b.x) < M + SB_MEDIO + 12.0f && fabsf(cz - b.z) < M + SB_MEDIO + 16.0f) mal = true;
			}
			if (fabsf(cx - SB_C_X) < M + 22.0f && cz > SB_C_Z - 40.0f - M && cz < SB_C_Z + 110.0f + M) mal = true;
			for (size_t i = 0; i < g_huellas.size() && !mal; i++) {
				const glm::vec4& h = g_huellas[i];
				if (cx > h.x - M - 8.0f && cx < h.z + M + 8.0f && cz > h.y - M - 8.0f && cz < h.w + M + 8.0f) mal = true;
			}
			if (mal) continue;
			// alturas del terreno
			std::vector<float> interior, anillo;
			for (int i = 0; i <= 8; i++)
				for (int j = 0; j <= 8; j++)
					interior.push_back(ter->Superficie(cx - M + 2.0f * M * i / 8.0f, cz - M + 2.0f * M * j / 8.0f));
			for (int i = 0; i <= 12; i++) {
				float t = -M + 2.0f * M * i / 12.0f;
				anillo.push_back(ter->Superficie(cx + t, cz - M));
				anillo.push_back(ter->Superficie(cx + t, cz + M));
				anillo.push_back(ter->Superficie(cx - M, cz + t));
				anillo.push_back(ter->Superficie(cx + M, cz + t));
			}
			std::vector<float> orden = interior;
			std::sort(orden.begin(), orden.end());
			float nivel = orden[(size_t)(orden.size() * 0.4f)];
			int arriba = 0;
			for (size_t i = 0; i < anillo.size(); i++)
				if (anillo[i] >= nivel) arriba++;
			float punt = (float)arriba / (float)anillo.size();
			punt -= 0.002f * (orden.back() - orden.front());
			// terreno plano
			punt -= 0.0005f * fabsf(dInicio - 70.0f);
			if (punt > mejorPunt) {
				mejorPunt = punt;
				mejor = glm::vec3(cx, nivel + 0.15f, cz);
			}
		}
	}
	return mejor;
}

#ifdef __linux__ 
#define ZeroMemory(x,y) memset(x,0,y)
#define wcscpy_s(x,y,z) wcscpy(x,z)
#define wcscat_s(x,y,z) wcscat(x,z)
#endif

Scenario::Scenario(Camera *cam) {
    glm::vec3 translate;
	glm::vec3 scale;
    Model* model = new Model("models/Cube/Cube.obj", cam);
	translate = glm::vec3(0.0f, 0.0f, 3.0f);
	scale = glm::vec3(0.25f, 0.25f, 0.25f);
	model->setScale(&scale);
	model->setTranslate(&translate);
	model->setNextTranslate(&translate);
	InitGraph(model);
}
Scenario::Scenario(Model *camIni) {
    InitGraph(camIni);
}
void Scenario::InitGraph(Model *main) {
    float matAmbient[] = { 1,1,1,1 };
	float matDiff[] = { 1,1,1,1 };
	angulo = 0;
	camara = main;
	srand((unsigned int)time(NULL));
	// skydome
	sky = new SkyDome(32, 32, 20, (WCHAR*)L"skydome/DigitalSky.jpg", main->cameraDetails);
	// terreno
	terreno = new Terreno((WCHAR*)L"skydome/terreno_plano.png", (WCHAR*)L"skydome/grid.jpg", 400, 400, main->cameraDetails);
	// agua de inundacion
	water = new Water((WCHAR*)L"textures/terreno.bmp", (WCHAR*)L"textures/water.bmp", 400, 400, camara->cameraDetails);
	glm::vec3 translate;
	glm::vec3 scale;
	glm::vec3 rotation;
	// cargar modelos
	ourModel.emplace_back(main);
	Model* model;
	
	// combate
	combate = new Combate(main->cameraDetails);

	// Server Box y plataformas
	initServerBoxes(main->cameraDetails);

	// hackeo
	hackeo = new Hackeo(main->cameraDetails);
	victoria = new PantallaVictoria(main->cameraDetails);
	std::wstring textoAviso(L"Presiona E para hackear la terminal");
	avisoTerminal = new Texto(textoAviso, 0.30, 0, SCR_WIDTH / 2.0f - 220.0f, SCR_HEIGHT - 90.0f, 0, main->cameraDetails);
	avisoActual = L"";
	std::wstring textoObjetivo(L"OBJETIVO: Hackea los Server Box y junta los 3 floppies");
	objetivoTexto = new Texto(textoObjetivo, 0.35, 0, 20.0f, 80.0f, 0, main->cameraDetails);
	objetivoActual = textoObjetivo;
	std::wstring textoFloppies(L"FLOPPIES 0 / 3");
	floppyTexto = new Texto(textoFloppies, 0.30, 0, SCR_WIDTH - 250.0f, 60.0f, 0, main->cameraDetails);
	floppyActual = textoFloppies;

	// muro y puerta
	initMuro(main->cameraDetails);

	// Dash
	initDashAnimations(main);

	// enemigos Construct
	for (int k = 0; k < 3; k++) {
		model = new Model("models/Construct/superhot_enemy_combate.glb", main->cameraDetails);
		ourModel.emplace_back(model);
		try {
			std::vector<Animation> enemyAnims = Animation::loadAllAnimations("models/Construct/superhot_enemy_combate.glb", model->GetBoneInfoMap(), model->getBonesInfo(), model->GetBoneCount());
			for (Animation& animation : enemyAnims)
				model->setAnimator(Animator(animation));
			model->setAnimation(0);
		} catch (...) {
			ERRORL("No se pudo cargar la animacion del enemigo", "ANIMACION");
		}
		combate->agregarEnemigo(model, Enemigo::CONSTRUCT, 0.0f, 0.0f, terreno);
	}

	// edificios
	g_huellas.clear();
	for (size_t k = 0; k < sizeof(EDIFICIOS) / sizeof(EDIFICIOS[0]); k++) {
		const EdificioDef& ed = EDIFICIOS[k];
		model = new Model(ed.archivo, main->cameraDetails);
		translate = glm::vec3(ed.x, terreno->Superficie(ed.x, ed.z), ed.z);
		model->setTranslate(&translate);
		model->setNextTranslate(&translate);
		model->setRotY(ed.rotY);
		model->setNextRotY(ed.rotY);
		model->ignoreAABB = true;
		model->walkeable = false;
		ourModel.emplace_back(model);
		combate->agregarObstaculoModelo(model, ed.rotY);
		g_huellas.push_back(huellaEdificio(model, ed.rotY));
	}

	// lago
	lagoPos = buscarLago(terreno, serverBoxes);
	lago = new Water((WCHAR*)L"textures/terreno.bmp", (WCHAR*)L"textures/lago_binario.png", LAGO_MEDIO * 2.0f, LAGO_MEDIO * 2.0f, main->cameraDetails);
	lago->setTranslate(&lagoPos);
	combate->agregarZonaVedada(glm::vec3(lagoPos.x - LAGO_MEDIO - 3.0f, -100.0f, lagoPos.z - LAGO_MEDIO - 3.0f),
		glm::vec3(lagoPos.x + LAGO_MEDIO + 3.0f, 200.0f, lagoPos.z + LAGO_MEDIO + 3.0f));

	// drones y clima
	drones = new Drones(main->cameraDetails, combate, terreno, ourModel);
	combate->setObjetivosAereos(drones);
	clima = new Clima(main->cameraDetails, water, CLIMA_NIVEL_BASE, CLIMA_NIVEL_MAX);

	// enemigos Bug
	for (int k = 0; k < 4; k++) {
		model = new Model("models/spider/lava_scorpion.glb", main->cameraDetails);
		ourModel.emplace_back(model);
		combate->agregarEnemigo(model, Enemigo::BUG, 0.0f, 0.0f, terreno);
	}

	ModelAttributes m;
	
	// posicion aleatoria de enemigos
	combate->reaparecerAleatorio(terreno, INICIO_DASH, DIST_MIN_ENEMIGOS);

	inicializaBillboards();
	}

void Scenario::inicializaBillboards() {
	// vegetacion
	unsigned int semilla = 20241126u;
	auto rnd = [&]() { semilla = semilla * 1664525u + 1013904223u; return (float)(semilla >> 8) / 16777216.0f; };
	std::vector<glm::vec2> puestos;
	// lugar libre para planta
	auto libre = [&](float x, float z) {
		if (fabsf(x) > 148.0f || fabsf(z) > 148.0f) return false;
		if (glm::length(glm::vec2(x - 5.0f, z + 5.0f)) < 14.0f) return false;
		for (size_t i = 0; i < serverBoxes.size(); i++) {
			const glm::vec3& b = serverBoxes[i]->getBase();
			if (fabsf(x - b.x) < SB_MEDIO + 10.0f && z > b.z - SB_MEDIO - 10.0f && z < b.z + SB_MEDIO + 24.0f) return false;
		}
		if (fabsf(x - SB_C_X) < 14.0f && z > SB_C_Z && z < SB_C_Z + 100.0f) return false;
		if (fabsf(x) < 16.0f && z > 30.0f) return false;
		if (fabsf(x - lagoPos.x) < LAGO_MEDIO + 4.0f && fabsf(z - lagoPos.z) < LAGO_MEDIO + 4.0f) return false;
		if (glm::length(glm::vec2(x - gateReaderPos.x, z - gateReaderPos.z)) < 12.0f) return false;
		for (size_t i = 0; i < g_huellas.size(); i++) {
			const glm::vec4& h = g_huellas[i];
			if (x > h.x - 6.0f && x < h.z + 6.0f && z > h.y - 6.0f && z < h.w + 6.0f) return false;
		}
		for (size_t i = 0; i < puestos.size(); i++)
			if (glm::length(glm::vec2(x, z) - puestos[i]) < 12.0f) return false;
		return true;
	};
	// punto libre al azar
	auto buscar = [&](float& x, float& z) {
		for (int intento = 0; intento < 3000; intento++) {
			x = (rnd() * 2.0f - 1.0f) * 148.0f;
			z = (rnd() * 2.0f - 1.0f) * 148.0f;
			if (libre(x, z)) {
				puestos.push_back(glm::vec2(x, z));
				return true;
			}
		}
		return false;
	};
	// arboles
	auto sembrar = [&](const wchar_t* textura, float tam, int cantidad) {
		Billboard* arbol = NULL;
		for (int i = 0; i < cantidad; i++) {
			float x, z;
			if (!buscar(x, z)) break;
			float y = terreno->Superficie(x, z) + tam * 0.5f;
			if (arbol == NULL) {
				arbol = new Billboard((WCHAR*)textura, tam, tam, x, y, z, camara->cameraDetails);
				billBoard.emplace_back(arbol);
			} else {
				ModelAttributes mAttr;
				glm::vec3 pos(x, y, z);
				mAttr.setTranslate(&pos);
				arbol->getModelAttributes()->push_back(mAttr);
			}
		}
	};
	sembrar(L"billboards/arbolCircuito.png", 6.0f, 24);
	sembrar(L"billboards/arbolCircuito2.png", 8.0f, 14);

	// arboles animados
	for (int k = 0; k < 4; k++) {
		float x, z;
		if (!buscar(x, z)) break;
		BillboardAnimation *billBoardAnimated = new BillboardAnimation();
		float ye = terreno->Superficie(x, z) + 3;
		for (int frameArbol = 1; frameArbol < 4; frameArbol++) {
			wchar_t textura[50] = { L"billboards/arbolCircuito" };
			if (frameArbol != 1) {
				wchar_t convert[25];
				swprintf(convert, 25, L"%d", frameArbol);
				wcscat_s(textura, 50, convert);
			}
			wcscat_s(textura, 50, L".png");
			billBoardAnimated->pushFrame(new Billboard((WCHAR*)textura, 6, 6, x, ye, z, camara->cameraDetails));
		}
		billBoardAnim.emplace_back(billBoardAnimated);
	}

	// sprites animados
	std::vector<std::wstring> texturasSprite = {
		L"billboards/arbolCircuito.png",
		L"billboards/arbolCircuito2.png",
		L"billboards/arbolCircuito3.png",
		L"billboards/arbolCircuito4_rgba.png"
	};
	for (int k = 0; k < 3; k++) {
		float x, z;
		if (!buscar(x, z)) break;
		float ye = terreno->Superficie(x, z) + 3;
		spriteSec.emplace_back(new spritesec(texturasSprite, 6, 6, x, ye, z, camara->cameraDetails));
	}
}

	// render
Scene* Scenario::Render() {
	clearScreen();

	if (this->animacion > 10) {
		for (BillboardAnimation *b : billBoardAnim){
			b->nextAnimation();
		}
		this->animacion = 0;
	} else {
		animacion = animacion + (1 * gameTime.deltaTime/100);
	}
	// timer de sprites
	const float intervaloSprite = 3.0f;
	if (this->animacionSprite > intervaloSprite) {
		for (spritesec *s : spriteSec)
			s->nextFrame();
		this->animacionSprite = 0;
	} else {
		animacionSprite = animacionSprite + (1 * gameTime.deltaTime / 100);
	}
	// domo
	sky->Draw();
	// terreno
	terreno->Draw();
	if (lago != NULL)
		lago->Draw();
	clima->dibujarAgua();
	// billboards
	for (int i = 0; i < billBoard.size(); i++)
		billBoard[i]->Draw();
	for (int i = 0; i < billBoardAnim.size(); i++)
		billBoardAnim[i]->Draw();
	for (int i = 0; i < spriteSec.size(); i++)
		spriteSec[i]->Draw();
	for (int i = 0; i < billBoard2D.size(); i++)
		billBoard2D[i]->Draw();
	// muro y puerta
	for (size_t i = 0; i < muros.size(); i++)
		muros[i]->Draw();
	if (gateVisual != NULL)
		gateVisual->Draw();
	// modelos
	bool ocultarJugador = (camara != NULL && !camara->cameraDetails->getFirstPerson());
	for (int i = 0; i < ourModel.size(); i++) {
		if (ocultarJugador && ourModel[i] == camara)
			continue;
		ourModel[i]->Draw();
	}
	// proyectiles de drones
	if (drones != NULL)
		drones->dibujar();
	// pistola
	if (combate != NULL && (hackeo == NULL || !hackeo->activo()))
		combate->dibujarArma(camara);
	// hackeo
	if (hackeo != NULL)
		hackeo->dibujar();
	if (hackeo == NULL || !hackeo->activo()) {
		if (clima != NULL && !juegoTerminado)
			clima->dibujarLluvia();
		if (combate != NULL)
			combate->dibujar();
		if (objetivoTexto != NULL)
			objetivoTexto->Draw();
		if (floppyTexto != NULL)
			floppyTexto->Draw();
		if (avisoTerminal != NULL && !avisoActual.empty())
			avisoTerminal->Draw();
	}
	// pantalla de victoria
	if (victoria != NULL && victoria->estaVisible())
		victoria->dibujar();
	for (int i = 0; i < ourText.size(); i++) {
		ourText[i]->Draw();
	}
	return this;
}
	
std::vector<Model*> *Scenario::getLoadedModels() {
	return &ourModel;
}
std::vector<Billboard*> *Scenario::getLoadedBillboards() {
	return &billBoard;
}
std::vector<Billboard2D*> *Scenario::getLoadedBillboards2D(){
	return &billBoard2D;
}
std::vector<spritesec*> *Scenario::getLoadedSpriteSec(){
	return &spriteSec;
}
std::vector<Texto*> *Scenario::getLoadedText(){
	return &ourText;
}
std::vector<BillboardAnimation*> *Scenario::getLoadedBillboardsAnimation(){
	return &billBoardAnim;
}

Model* Scenario::getMainModel() {
	return this->camara;
}
void Scenario::setMainModel(Model* mainModel){
	this->camara = mainModel;
}
float Scenario::getAngulo() {
	return this->angulo;
}
void Scenario::setAngulo(float angulo) {
	this->angulo = angulo;
}
// Server Box
void Scenario::initServerBoxes(Camera* cam) {
	// crear Server Box
	serverBoxes.push_back(new ServerBox(cam, terreno, combate, ourModel, SB_A_X, SB_A_Z, -1.0f, 0, 1));
	serverBoxes.push_back(new ServerBox(cam, terreno, combate, ourModel, SB_B_X, SB_B_Z, -1.0f, 1, 2));
	ServerBox* cielo = new ServerBox(cam, terreno, combate, ourModel, SB_C_X, SB_C_Z, SB_C_ALTURA, 2, 2);
	serverBoxes.push_back(cielo);
	pisosAereos.push_back(cielo->getSoportePiso());
	// escalera
	escalera = new Plataformas(cam, terreno, ourModel, SB_C_X, SB_C_Z + SB_MEDIO + 4.5f, SB_C_ALTURA);
}

void Scenario::setAviso(const std::wstring& t) {
	if (avisoTerminal == NULL || t == avisoActual)
		return;
	avisoActual = t;
	if (!t.empty()) {
		std::wstring tmp = t;
		avisoTerminal->initTexto(tmp);
	}
}

void Scenario::setObjetivo(const std::wstring& t) {
	if (objetivoTexto == NULL || t == objetivoActual)
		return;
	objetivoActual = t;
	std::wstring tmp = t;
	objetivoTexto->initTexto(tmp);
}

void Scenario::setFloppyTexto(int n) {
	if (floppyTexto == NULL)
		return;
	std::wstring t = L"FLOPPIES " + std::to_wstring(n) + L" / 3";
	if (t == floppyActual)
		return;
	floppyActual = t;
	floppyTexto->initTexto(t);
}

// logica del nivel
void Scenario::updateServerBox() {
	if (camara == NULL || serverBoxes.empty())
		return;
	const float RADIO = 9.0f;
	glm::vec3 p = *camara->getTranslate();
	// terminal cercana
	auto cerca = [&](const glm::vec3& a, float radio) {
		return glm::length(glm::vec2(p.x - a.x, p.z - a.z)) < radio && fabsf(p.y - a.y) < 9.0f;
	};
	float dt = (float)(gameTime.deltaTime / 1000.0);
	bool e = KEYS['E'];

	for (size_t i = 0; i < serverBoxes.size(); i++)
		serverBoxes[i]->actualizar(dt);

	if (hackeo != NULL && hackeo->activo()) {
		// minijuego en curso
		Hackeo::Resultado r = hackeo->actualizar(dt);
		if (r == Hackeo::VICTORIA && cajaActiva >= 0) {
			ServerBox* sb = serverBoxes[cajaActiva];
			if (hackeoActual == HACK_EXTERIOR) {
				sb->abrirPuerta();
				sb->setFase(ServerBox::INTERIOR);
				bannerTexto = L"PUERTA ABIERTA: hackea la terminal de adentro";
				tBanner = 5.0f;
			} else {
				sb->mostrarFloppy(p);
				sb->setFase(ServerBox::FLOPPY);
				bannerTexto = L"ACCESO CONCEDIDO: toma el floppy disk con E";
				tBanner = 5.0f;
			}
		}
		minijuegoActivo = hackeo->activo();
		setAviso(L"");
	} else {
		minijuegoActivo = false;
		bool interactua = e && !prevInteract;
		std::wstring aviso;
		bool atendido = false;
		for (size_t i = 0; i < serverBoxes.size() && !atendido; i++) {
			ServerBox* sb = serverBoxes[i];
			if (sb->getFase() == ServerBox::FLOPPY) {
				if (sb->floppyAlAlcance(p, RADIO) && fabsf(p.y - sb->getPosicionFloppy().y) < 9.0f) {
					aviso = L"Presiona E para tomar el floppy disk";
					atendido = true;
					if (interactua) {
						sb->tomarFloppy();
						floppies++;
						setFloppyTexto(floppies);
						if (sb->esAereo())
							terminarEventoClima();
						if (floppies >= 3)
							bannerTexto = L"3 / 3 FLOPPIES: ve a la puerta del muro";
						else
							bannerTexto = L"FLOPPY " + std::to_wstring(floppies) + L" / 3: sal del Server Box";
						tBanner = 6.0f;
					}
				}
			} else if (sb->getFase() == ServerBox::PUERTA) {
				if (cerca(sb->getTerminalExterior(), RADIO)) {
					aviso = L"Presiona E para hackear la terminal";
					atendido = true;
					if (interactua && hackeo != NULL) {
						cajaActiva = (int)i;
						hackeoActual = HACK_EXTERIOR;
						hackeo->iniciar(sb->getMinijuegoExterior());
						minijuegoActivo = true;
					}
				}
			} else if (sb->getFase() == ServerBox::INTERIOR) {
				if (cerca(sb->getTerminalInterior(), RADIO)) {
					aviso = L"Presiona E para hackear la terminal";
					atendido = true;
					if (interactua && hackeo != NULL) {
						cajaActiva = (int)i;
						hackeoActual = HACK_INTERIOR;
						hackeo->iniciar(sb->getMinijuegoInterior());
						minijuegoActivo = true;
					}
				}
			}
		}
		if (!atendido && gateVisual != NULL && cerca(gateReaderPos, RADIO + 3.0f) && gateTarget == 0.0f) {
			if (floppies >= 3) {
				aviso = L"Presiona E para insertar los 3 floppy disks";
				if (interactua) {
					gateTarget = gateOpenHeight;
					puertaMuroAbierta = true;
					bannerTexto = L"PUERTA ABIERTA: cruza para terminar";
					tBanner = 5.0f;
				}
			} else {
				aviso = L"Puerta bloqueada: floppies " + std::to_wstring(floppies) + L" / 3";
			}
		}
		// mensaje temporal
		if (tBanner > 0.0f) {
			tBanner -= dt;
			if (aviso.empty() && tBanner > 0.0f)
				aviso = bannerTexto;
		}
		setAviso(aviso);
	}
	prevInteract = e;

	// salir de Server Box
	for (size_t i = 0; i < serverBoxes.size(); i++) {
		ServerBox* sb = serverBoxes[i];
		if (sb->getFase() == ServerBox::COMPLETO && !sb->getSalidaAvisada() && !sb->dentro(p)) {
			sb->setSalidaAvisada(true);
			alSalirDeServerBox((int)i);
		}
	}

	updateGate();

	// cruzar puerta
	if (puertaMuroAbierta && !nivelCompleto && p.z > MURO_HALF + MURO_GROSOR + 2.0f && glm::abs(p.x) < PUERTA_ANCHO * 0.5f)
		nivelCompleto = true;

	if (nivelCompleto)
		setObjetivo(L"NIVEL COMPLETADO");
	else if (puertaMuroAbierta)
		setObjetivo(L"OBJETIVO: Cruza la puerta");
	else if (floppies >= 3)
		setObjetivo(L"OBJETIVO: Lleva los 3 floppies a la puerta del muro");
	else if (clima != NULL && clima->estaActivo())
		setObjetivo(L"OBJETIVO: Sube las plataformas al Server Box del cielo");
	else
		setObjetivo(L"OBJETIVO: Hackea los Server Box y junta los 3 floppies");
}

// al salir de Server Box
void Scenario::alSalirDeServerBox(int idx) {
	glm::vec3 p = *camara->getTranslate();
	// nueva oleada
	combate->reaparecerAleatorio(terreno, p, 70.0f);
	if (serverBoxes[idx]->esAereo())
		return;
	salidasDeSuelo++;
	if (salidasDeSuelo == 2) {
		iniciarEventoClima();
	} else {
		bannerTexto = L"NUEVA OLEADA: enemigos en el mapa";
		tBanner = 4.0f;
	}
}

// iniciar clima
void Scenario::iniciarEventoClima() {
	clima->iniciar();
	drones->invocar(*camara->getTranslate());
	escalera->iniciar();
	bannerTexto = L"ALERTA: LLUVIA E INUNDACION. Busca las plataformas";
	tBanner = 7.0f;
}

// terminar clima
void Scenario::terminarEventoClima() {
	clima->detener();
	drones->retirar();
}

// soportes de plataformas
void Scenario::aplicarSoportes() {
	if (camara == NULL)
		return;
	glm::vec3 p = *camara->getTranslate();
	if (!soporteYInit) {
		soporteYPrevia = p.y;
		soporteYInit = true;
		return;
	}
	float prevY = soporteYPrevia;
	float dy = p.y - prevY;
	const Soporte* elegido = NULL;
	auto probar = [&](const Soporte& s) {
		if (!s.estaActivo()) return;
		if (!s.contiene(p.x, p.z)) return;
		if (prevY < s.getTop() - 0.8f) return;
		if (p.y > s.getTop() + 0.05f) return;
		if (dy > 0.05f) return;
		if (elegido == NULL || s.getTop() > elegido->getTop())
			elegido = &s;
	};
	for (size_t i = 0; i < pisosAereos.size(); i++)
		probar(pisosAereos[i]);
	if (escalera != NULL) {
		const std::vector<Soporte>& pasos = escalera->getSoportes();
		for (size_t i = 0; i < pasos.size(); i++)
			probar(pasos[i]);
	}
	if (elegido != NULL) {
		p.y = elegido->getTop();
		camara->setTranslate(&p);
		camara->setNextTranslate(&p);
		glm::vec3 v = *camara->getVelocity();
		v.y = 0.0f;
		camara->setVelocity(&v);
		camara->cameraDetails->CamaraUpdate(camara->getRotY(), camara->getTranslate());
	}
	soporteYPrevia = p.y;
}

// subir puerta
void Scenario::updateGate() {
	if (gateVisual == NULL || gateOffset == gateTarget)
		return;
	float step = 8.0f * gameTime.deltaTime / 1000.0f;
	if (gateOffset < gateTarget) gateOffset = glm::min(gateOffset + step, gateTarget);
	else gateOffset = glm::max(gateOffset - step, gateTarget);
	glm::vec3 vis(0.0f, gateOffset, 0.0f);
	gateVisual->setTranslate(&vis);
	if (gateCol != NULL) {
		glm::vec3 col = gateColBase + vis;
		gateCol->setTranslate(&col);
		gateCol->setNextTranslate(&col);
	}
}

// crear muro
void Scenario::initMuro(Camera* cam) {
	const char* TEX_MURO = "textures/muro_circuito.png";
	const char* TEX_PUERTA = "textures/puerta_circuito.png";
	const float H = MURO_HALF, O = MURO_HALF + MURO_GROSOR, W2 = PUERTA_ANCHO * 0.5f;

	// base y tope del muro
	float minY = 1.0e9f, maxY = -1.0e9f;
	for (float t = -H; t <= H; t += 20.0f) {
		float ys[4] = { terreno->Superficie(t, -H), terreno->Superficie(t, H), terreno->Superficie(-H, t), terreno->Superficie(H, t) };
		for (int i = 0; i < 4; i++) {
			minY = glm::min(minY, ys[i]);
			maxY = glm::max(maxY, ys[i]);
		}
	}
	const float y0 = minY - 4.0f;
	const float y1 = maxY + MURO_ALTO;

	// caja de muro
	auto pieza = [&](float xa, float xb, float ya, float yb, float za, float zb) {
		float cx = (xa + xb) * 0.5f, cy = (ya + yb) * 0.5f, cz = (za + zb) * 0.5f;
		float hx = (xb - xa) * 0.5f, hy = (yb - ya) * 0.5f, hz = (zb - za) * 0.5f;
		muros.emplace_back(new MuroCircuito(cam, TEX_MURO, cx, cy, cz, hx, hy, hz, 16.0f));
		glm::vec3 center(cx, cy, cz);
		CollitionBox* wall = new CollitionBox(cx, cy, cz, hx, hy, hz, cam);
		wall->setNextTranslate(&center);
		wall->ignoreAABB = true;
		wall->walkeable = false;
		ourModel.emplace_back(wall);
		combate->agregarObstaculo(glm::vec3(xa, ya, za), glm::vec3(xb, yb, zb));
	};
	pieza(-O, O, y0, y1, -O, -H);
	pieza(-O, -H, y0, y1, -H, H);
	pieza(H, O, y0, y1, -H, H);
	pieza(-O, -W2, y0, y1, H, O);
	pieza(W2, O, y0, y1, H, O);
	pieza(-W2, W2, y0 + PUERTA_ALTO, y1, H, O);

	// puerta
	{
		float xa = -W2 - 0.1f, xb = W2 + 0.1f, za = H + 0.4f, zb = O - 0.4f;
		float cx = (xa + xb) * 0.5f, cy = y0 + PUERTA_ALTO * 0.5f, cz = (za + zb) * 0.5f;
		float hx = (xb - xa) * 0.5f, hy = PUERTA_ALTO * 0.5f, hz = (zb - za) * 0.5f;
		gateVisual = new MuroCircuito(cam, TEX_PUERTA, cx, cy, cz, hx, hy, hz, 12.0f);
		gateColBase = glm::vec3(cx, cy, cz);
		glm::vec3 center = gateColBase;
		CollitionBox* col = new CollitionBox(cx, cy, cz, hx, hy, hz, cam);
		col->setNextTranslate(&center);
		col->ignoreAABB = true;
		col->walkeable = false;
		ourModel.emplace_back(col);
		gateCol = col;
		gateOpenHeight = PUERTA_ALTO + 0.5f;
	}

	// terminal de la puerta
	gateReaderPos = glm::vec3(W2 + 10.0f, 0.0f, H - 9.0f);
	gateReaderPos.y = terreno->Superficie(gateReaderPos.x, gateReaderPos.z);
	Model* lector = new Model("models/terminal/terminal.glb", cam);
	const float TERMINAL_ALTO = 4.2f;
	glm::vec3 lectorScale(TERMINAL_ALTO / 157.96f);
	lector->setTranslate(&gateReaderPos);
	lector->setNextTranslate(&gateReaderPos);
	lector->setScale(&lectorScale);
	lector->setRotY(180.0f);
	lector->ignoreAABB = true;
	lector->walkeable = false;
	ourModel.emplace_back(lector);
}

// cargar animaciones de Dash
void Scenario::initDashAnimations(Model* player) {
	try {
		std::vector<Animation> animations = Animation::loadAllAnimations("models/Dash/dash_mixamo.glb", player->GetBoneInfoMap(), player->getBonesInfo(), player->GetBoneCount());
		for (Animation& animation : animations)
			player->setAnimator(Animator(animation));
		player->setAnimation(DASH_IDLE);
		dashAnim = DASH_IDLE;
	} catch (...) {
		ERRORL("No se pudieron cargar las animaciones de Dash", "ANIMACION");
	}
}

// elegir animacion de Dash
void Scenario::updateDashAnimation() {
	if (camara == NULL || camara->getAnimator().empty())
		return;
	glm::vec3 pos = *camara->getTranslate();
	if (!dashPrevInit) {
		dashPrevPos = pos;
		dashPrevInit = true;
		return;
	}
	float dt = gameTime.deltaTime / 1000.0f;
	if (dt <= 0.0f)
		return;
	float speedXZ = glm::length(glm::vec2(pos.x - dashPrevPos.x, pos.z - dashPrevPos.z)) / dt;
	float dy = pos.y - dashPrevPos.y;
	dashPrevPos = pos;

	// en el piso
	dashStillFrames = glm::abs(dy) < 0.01f ? glm::min(dashStillFrames + 1, 3) : 0;
	bool onTerrain = (pos.y - terreno->Superficie(pos.x, pos.z)) < 0.25f;
	bool grounded = onTerrain || dashStillFrames >= 2;

	// animacion al moverse
	const int DASH_MOVE_ANIM = DASH_RUN;
	int want;
	if (grounded)
		want = speedXZ > 1.0f ? DASH_MOVE_ANIM : DASH_IDLE;
	else if (dy < -0.01f)
		want = DASH_FALL;
	else if (dy > 0.01f)
		want = DASH_JUMP;
	else
		want = (dashAnim == DASH_JUMP || dashAnim == DASH_FALL) ? dashAnim : DASH_FALL;
	if (want != dashAnim) {
		camara->setAnimation(want);
		dashAnim = want;
	}
}

int Scenario::update() {
	int r = Scene::update();
	float dt = (float)(gameTime.deltaTime / 1000.0);
	aplicarSoportes();
	updateServerBox();
	if (nivelCompleto && !juegoTerminado) {
		// juego terminado
		juegoTerminado = true;
		if (victoria != NULL)
			victoria->mostrar(floppies, tiempoJuego);
	}
	if (juegoTerminado) {
		if (victoria != NULL && victoria->actualizar()) {
#ifdef _WIN32
			PostQuitMessage(0);
#endif
		}
		return r;
	}
	tiempoJuego += dt;
	updateDashAnimation();
	if (combate != NULL)
		combate->actualizar(dt, terreno, camara);
	if (escalera != NULL)
		escalera->actualizar(dt);
	if (clima != NULL)
		clima->actualizar(dt);
	if (drones != NULL) {
		drones->actualizar(dt, *camara->getTranslate());
		if (estabaMuerto && !jugadorMuerto)
			drones->limpiarProyectiles();
	}
	estabaMuerto = jugadorMuerto;
	return r;
}

SkyDome* Scenario::getSky() {
	return sky;
}
Terreno* Scenario::getTerreno() {
	return terreno;
}

Scenario::~Scenario() {
	minijuegoActivo = false;
	jugadorMuerto = false;
	juegoTerminado = false;
	if (this->victoria != NULL) {
		delete this->victoria;
		this->victoria = NULL;
	}
	if (this->combate != NULL) {
		delete this->combate;
		this->combate = NULL;
	}
	if (this->drones != NULL) {
		delete this->drones;
		this->drones = NULL;
	}
	if (this->clima != NULL) {
		delete this->clima;
		this->clima = NULL;
	}
	if (this->escalera != NULL) {
		delete this->escalera;
		this->escalera = NULL;
	}
	for (size_t i = 0; i < serverBoxes.size(); i++)
		delete serverBoxes[i];
	serverBoxes.clear();
	if (this->floppyTexto != NULL) {
		delete this->floppyTexto;
		this->floppyTexto = NULL;
	}
	if (this->hackeo != NULL) {
		delete this->hackeo;
		this->hackeo = NULL;
	}
	if (this->avisoTerminal != NULL) {
		delete this->avisoTerminal;
		this->avisoTerminal = NULL;
	}
	if (this->objetivoTexto != NULL) {
		delete this->objetivoTexto;
		this->objetivoTexto = NULL;
	}
	for (size_t i = 0; i < muros.size(); i++)
		delete muros[i];
	muros.clear();
	if (this->gateVisual != NULL) {
		delete this->gateVisual;
		this->gateVisual = NULL;
	}
	if (this->sky != NULL) {
		delete this->sky;
		this->sky = NULL;
	}
	if (this->terreno != NULL) {
		delete this->terreno;
		this->terreno = NULL;
	}
	if (this->water != NULL) {
		delete this->water;
		this->water = NULL;
	}
	if (this->lago != NULL) {
		delete this->lago;
		this->lago = NULL;
	}
	if (billBoard.size() > 0)
		for (int i = 0; i < billBoard.size(); i++)
			delete billBoard[i];
	this->billBoard.clear();
	if (billBoardAnim.size() > 0)
		for (int i = 0; i < billBoardAnim.size(); i++)
			delete billBoardAnim[i];
	this->billBoardAnim.clear();
	if (billBoard2D.size() > 0)
		for (int i = 0; i < billBoard2D.size(); i++)
			delete billBoard2D[i];
	this->billBoard2D.clear();
	if (spriteSec.size() > 0)
		for (int i = 0; i < spriteSec.size(); i++)
			delete spriteSec[i];
	this->spriteSec.clear();
	if (ourText.size() > 0)
		for (int i = 0; i < ourText.size(); i++)
			if (!(ourText[i]->name.compare("FPSCounter") == 0 || ourText[i]->name.compare("Coordenadas") == 0))
				delete ourText[i];
	this->ourText.clear();
	if (ourModel.size() > 0)
		for (int i = 0; i < ourModel.size(); i++)
			if (ourModel[i] != camara)
			delete ourModel[i];
	this->ourModel.clear();
}
