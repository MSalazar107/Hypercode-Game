#ifndef _spritesec
#define _spritesec
#include "Base/Utilities.h"
#include "Base/Billboard.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <string>
#include <vector>

#include "Base/glext.h"
#include "Base/wglext.h"

// Sprite animado por secuencia de texturas.
// El constructor recibe una lista de texturas (una por cuadro de la animacion),
// por lo que puede haber mas de una textura. El cuadro que se dibuja se elige
// con un indice (current) que se avanza desde el timer de la aplicacion.
class spritesec {
private:
    int current = 0;                 // indice del cuadro (textura) que se dibuja
    std::vector<Billboard*> frames;  // un billboard por cada textura de la secuencia
public:
    // texturas: rutas de las imagenes en el orden de la animacion
    spritesec(const std::vector<std::wstring>& texturas, float ancho, float alto,
              float x, float y, float z, Camera* camera) {
        frames.reserve(texturas.size());
        for (const std::wstring& textura : texturas) {
            // Billboard recibe WCHAR* no constante, por eso se copia la ruta
            std::wstring ruta = textura;
            frames.emplace_back(new Billboard((WCHAR*)ruta.c_str(), ancho, alto, x, y, z, camera));
        }
    }

    ~spritesec() {
        for (Billboard* frame : frames)
            delete frame;
        frames.clear();
    }

    // Pasa al siguiente cuadro; al llegar al ultimo regresa al primero (animacion ciclica)
    void nextFrame() {
        if (frames.empty()) return;
        current = (current + 1) % (int)frames.size();
    }

    // Indexa directamente una textura de la secuencia
    void setFrame(int idx) {
        if (frames.empty()) return;
        if (idx < 0) idx = 0;
        current = idx % (int)frames.size();
    }

    int getFrame() { return current; }
    int getFrameCount() { return (int)frames.size(); }

    // Dibuja solo el cuadro indicado por el indice actual
    void Draw() {
        if (!frames.empty())
            frames.at(current)->Draw();
    }
};

#endif
