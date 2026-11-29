#pragma once
#include "SkinBolaBlanca.h"
#include "objLoader.h"
#include "material.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

// A visual-only skin. The cue-ball collider and game physics remain unchanged.
class SkinPingui : public ISkinBlanca
{
public:
    const char* Nom() const override { return "Pingui"; }
    bool Carrega() override
    {
        Allibera();
        char ruta[] = ".\\objectes\\skins\\pingui\\pingui.obj";
        if (::GetFileAttributesA(ruta) == INVALID_FILE_ATTRIBUTES) return false;
        m_model = new COBJModel;
        if (m_model->LoadModel(ruta) != 0) { Allibera(); return false; }
        return true;
    }
    void Allibera() override { delete m_model; m_model = NULL; m_teCentre = false; }
    float DuradaEnrotllat() const override { return 0.28f; }
    float DuradaDesenrotllat() const override { return 0.36f; }

    void Dibuixa(GLuint sh, const EstatVisualSkin& ev, const ContextVisualBlanca& c) override
    {
        if (!m_model) return;
        const float p = (std::max)(0.0f, (std::min)(1.0f, ev.plec));
        const float e = p*p*(3.0f - 2.0f*p);
        const bool rodant = ev.estat == EstatSkinBlanca::Rolling;
        float yaw = InterpAngle(ev.yawBase, ev.yawApuntat, e);
        if (rodant)
        {
            if (!m_rodant) m_yawMoviment = ev.yawApuntat;
            if (m_teCentre)
            {
                const glm::vec3 d = c.centre - m_centreAnterior;
                const float d2 = d.x*d.x + d.y*d.y;
                // Ignore jitter and teleports; follow the direction after rebounds.
                if (d2 > 0.0000001f && d2 < 0.25f)
                    m_yawMoviment = std::atan2(d.y, d.x);
            }
            yaw = m_yawMoviment;
        }
        else if (ev.estat == EstatSkinBlanca::Uncurling)
        {
            if (m_estatAnterior != EstatSkinBlanca::Uncurling) m_yawSortida = m_yawAnterior;
            yaw = InterpAngle(ev.yawBase, m_yawSortida, e);
        }
        m_rodant = rodant;
        m_estatAnterior = ev.estat;
        m_yawAnterior = yaw;
        m_centreAnterior = c.centre;
        m_teCentre = true;

        // Stand tall at rest, then lean forward and slide on the belly.
        // Deliberately do not multiply by rotacioFisica: the penguin slides, not rolls.
        const float angle = 80.0f * e;
        const float escala = 1.42f - 0.45f * e;
        const float zMin = SuportInferior(angle);
        // Ground the lowest vertex at the same contact height as the original ball.
        const float dz = c.radi * (-1.0f - escala * zMin);
        glm::mat4 model = glm::translate(c.matriuBase, c.centre + glm::vec3(0.0f,0.0f,dz));
        model = glm::rotate(model, yaw, glm::vec3(0.0f,0.0f,1.0f));
        model = glm::rotate(model, glm::radians(angle), glm::vec3(0.0f,1.0f,0.0f));
        model = glm::scale(model, glm::vec3(c.radi * escala));
        CColor blanc; blanc.r = blanc.g = blanc.b = blanc.a = 1.0f;
        bool materials[5] = { false, true, true, true, true };
        SeleccionaColorMaterial(sh, blanc, materials);
        glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
        glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &model[0][0]);
        m_model->draw_TriVAO_OBJ(sh);
        glUniform1i(glGetUniformLocation(sh, "textur"), GL_TRUE);
    }
private:
    static float InterpAngle(float a,float b,float t)
    {
        const float pi = 3.14159265f;
        float d = b-a;
        while (d > pi) d -= 2.0f*pi;
        while (d < -pi) d += 2.0f*pi;
        return a + d*t;
    }
    static float SuportInferior(float angle)
    {
        // Sampled from the actual OBJ vertices, every five degrees.
        const float suport[19] = { -1.000000f, -1.019778f, -1.039307f, -1.059137f, -1.074431f, -1.085928f, -1.089160f, -1.087333f, -1.079710f, -1.063870f, -1.039933f, -1.008082f, -0.968558f, -0.922639f, -0.872480f, -0.815681f, -0.752675f, -0.717766f, -0.780000f };
        const float idx = (std::max)(0.0f, (std::min)(18.0f, angle/5.0f));
        const int i = (int)idx;
        if (i >= 18) return suport[18];
        return suport[i] + (suport[i+1]-suport[i])*(idx-i);
    }
    COBJModel* m_model = NULL;
    glm::vec3 m_centreAnterior = glm::vec3(0.0f);
    bool m_teCentre = false, m_rodant = false;
    float m_yawMoviment = 0.0f, m_yawAnterior = 0.0f, m_yawSortida = 0.0f;
    EstatSkinBlanca m_estatAnterior = EstatSkinBlanca::Idle;
};
