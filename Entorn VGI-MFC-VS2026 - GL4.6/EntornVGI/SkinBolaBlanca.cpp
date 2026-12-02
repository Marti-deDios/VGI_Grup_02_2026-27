// SkinBolaBlanca.cpp : Maquina d'estats, registre i skin classica (veure SkinBolaBlanca.h)

#include "pch.h"
#include "SkinBolaBlanca.h"
#include "SkinArmadillo.h"
#include "SkinPingui.h"
#include "constants.h"
#include "material.h"
#include "glut_geometry.h"
#include <algorithm>
#include <fstream>
#include <string>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cmath>

/* ------------------------------------------------------------------------- */
/*   SKIN CLASSICA: la bola texturada de sempre (identica a la que dibuixava   */
/*   escena.cpp abans de tenir skins). Es la skin de reserva.                */
/* ------------------------------------------------------------------------- */
namespace
{
	class SkinClassica : public ISkinBlanca
	{
	public:
		const char* Nom() const override { return "Classica"; }
		bool Carrega() override { return true; }

		void Dibuixa(GLuint sh_programID, const EstatVisualSkin&, const ContextVisualBlanca& ctx) override
		{
			CColor blanc;
			blanc.r = 1.0f; blanc.g = 1.0f; blanc.b = 1.0f; blanc.a = 1.0f;
			bool materialBola[5] = { false, true, true, true, true };
			SeleccionaColorMaterial(sh_programID, blanc, materialBola);

			glBindTexture(GL_TEXTURE_2D, ctx.textura);

			// Mateix ordre de transformacions que el codi original de la bola blanca.
			glm::mat4 model = glm::translate(ctx.matriuBase, ctx.centre);
			model = model * ctx.rotacioFisica;
			model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
			model = glm::rotate(model, glm::radians(180.0f), glm::vec3(1.0f, 0.0f, 0.0f));
			const float escala = ctx.radi / 0.2f;		// L'esfera unitat del joc te radi 0.2
			model = glm::scale(model, glm::vec3(escala, escala, escala));

			glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &model[0][0]);
			draw_TriEBO_Object(GLU_SPHERE);
		}
	};

	/* ---------------------------------------------------------------------- */
	/*   REGISTRE DE SKINS.  Per afegir-ne una: crear la classe i afegir una   */
	/*   linia aqui. L'index 0 ha de ser sempre la classica (skin de reserva). */
	/* ---------------------------------------------------------------------- */
    // VGI_TORTUGA_V4 - natacio pausada i mida visual ampliada.
    class SkinTortuga : public ISkinBlanca
    {
    public:
        const char* Nom() const override { return "Tortuga"; }
        bool Carrega() override { return true; }
        float DuradaEnrotllat() const override { return 0.30f; }
        float DuradaDesenrotllat() const override { return 0.44f; }
        void Dibuixa(GLuint sh, const EstatVisualSkin& ev, const ContextVisualBlanca& c) override
        {
            const float p = (std::max)(0.0f,(std::min)(1.0f,ev.plec));
            const float e = Suau(p);
            const bool rodant = ev.estat == EstatSkinBlanca::Rolling;
            const float ara = ev.tempsIdle;
            const float dtBrut = ara - m_tempsAnterior;
            const bool novaMostra = !m_teMostra || dtBrut < 0.0f || dtBrut > 0.25f;
            const float dt = novaMostra ? 0.0f : (std::min)(0.10f,dtBrut);
            if(novaMostra) {
                m_teMostra=true; m_yaw=ev.yawBase; m_direccio=ev.yawApuntat;
                m_velocitat=0; m_reaccio=0; m_fase=0; m_emissio=0;
                for(auto& b:m_bombolles) b.vida=0;
                m_centreAnterior=c.centre; m_tempsAnterior=ara;
            }
            // Inferim velocitat i direccio del desplacament real, nomes en XY.
            // No fem servir la matriu de rodolament: la tortuga mai es capgira.
            if(rodant && !m_rodant) m_direccio=ev.yawApuntat;
            if(dt>0.0001f) {
                const glm::vec3 d=c.centre-m_centreAnterior;
                const float dist=std::sqrt(d.x*d.x+d.y*d.y);
                float objectiuVel=0.0f;
                m_reaccio=(std::max)(0.0f,m_reaccio-dt*3.0f);
                if(rodant && dist>0.00001f && dist<0.7f && std::abs(d.z)<0.05f) {
                    const float direccio=std::atan2(d.y,d.x);
                    if(m_velocitat>0.2f && std::abs(Diferencia(m_direccio,direccio))>0.9f)
                        m_reaccio=1.0f; // reaccio visual als canvis sobtats de trajectoria
                    m_direccio=direccio;
                    objectiuVel=(std::min)(5.0f,dist/dtBrut);
                }
                m_velocitat+=(objectiuVel-m_velocitat)*(1.0f-std::exp(-12.0f*dt));
                const float objectiuYaw=rodant ? m_direccio : ev.yawBase+Diferencia(ev.yawBase,ev.yawApuntat)*e;
                m_yaw+=Diferencia(m_yaw,objectiuYaw)*(1.0f-std::exp(-7.0f*dt));
                m_yaw=std::atan2(std::sin(m_yaw),std::cos(m_yaw));
                m_fase=std::fmod(m_fase+dt*(4.2f+2.1f*m_velocitat),6.2831853f);
                for(auto& b:m_bombolles) {
                    if(b.vida>0) { b.vida=(std::max)(0.0f,b.vida-dt); b.pos.z+=dt*0.12f; }
                }
                if(rodant && objectiuVel>0.15f) {
                    m_emissio+=dt;
                    if(m_emissio>=0.125f) {
                        m_emissio=0;
                        Bombolla& b=m_bombolles[m_propera];
                        const float costat=(m_propera%2==0?1.0f:-1.0f)*c.radi*0.44f;
                        const glm::vec3 dir(std::cos(m_direccio),std::sin(m_direccio),0);
                        const glm::vec3 lateral(-dir.y,dir.x,0);
                        b.pos=c.centre-dir*c.radi*1.15f+lateral*costat;
                        b.vida=0.65f; b.radi=c.radi*(0.11f+0.035f*(m_propera%3));
                        m_propera=(m_propera+1)%12;
                    }
                } else m_emissio=0;
                m_centreAnterior=c.centre; m_tempsAnterior=ara;
            }
            m_rodant=rodant;
            const float nedant=rodant?(std::min)(1.0f,m_velocitat/1.5f):0.0f;
            const float escalaVisual=1.45f-0.208f*e;
            const float respiracio=0.025f*std::sin(ev.tempsIdle*2.7f)*(1.0f-nedant);
            const float balanceig=0.022f*std::sin(m_fase)*nedant;
            const glm::vec3 centreVisual=c.centre+glm::vec3(0,0,c.radi*(escalaVisual-1.0f));
            glm::mat4 base=glm::translate(c.matriuBase,centreVisual);
            base=glm::rotate(base,m_yaw,glm::vec3(0,0,1));
            base=glm::rotate(base,balanceig,glm::vec3(1,0,0));
            base=glm::scale(base,glm::vec3(c.radi*escalaVisual));
            const CColor closca={0.29f,0.19f,0.07f,1}, verd={0.31f,0.53f,0.19f,1};
            const CColor clar={0.54f,0.70f,0.29f,1}, fosc={0.12f,0.25f,0.09f,1};
            const CColor crema={0.78f,0.63f,0.32f,1}, ull={0.035f,0.045f,0.025f,1};
            // Closca ovalada en tots els estats: no es converteix en una esfera.
            const glm::mat4 shell=glm::scale(glm::translate(base,glm::vec3(0,0,-0.05f+respiracio)),glm::vec3(1.05f,0.82f,0.73f));
            Esfera(sh,shell,glm::vec3(0),glm::vec3(1),closca);
            for(int k=0;k<3;++k) {
                const float elev=(k-1)*0.84f;
                const int n=k==1?7:5;
                for(int i=0;i<n;++i) {
                    const float az=6.2831853f*(i+0.5f*(k%2))/n;
                    Escut(sh,shell,az,elev,k==1?0.31f:0.29f,i+k);
                }
            }
            Escut(sh,shell,0,1.5707963f,0.29f,1);
            Escut(sh,shell,0,-1.5707963f,0.29f,2);
            Esfera(sh,base,glm::vec3(0,0,-0.56f),glm::vec3(0.91f,0.69f,0.28f),crema);
            // Quatre aletes: pivot al cos, rotacions locals i moviment alternat.
            for(int s=-1;s<=1;s+=2) for(int j=-1;j<=1;j+=2) {
                const float fase=m_fase+(s>0?0.0f:3.14159265f)+(j<0?1.15f:0.0f);
                const float remada=std::sin(fase)*nedant;
                const float pujada=std::cos(fase)*nedant;
                glm::mat4 aleta=glm::translate(base,glm::vec3(j*0.64f,s*0.54f,-0.51f));
                aleta=glm::rotate(aleta,s*(j*0.48f+0.52f*remada-0.22f*e*(1.0f-nedant)),glm::vec3(0,0,1));
                aleta=glm::rotate(aleta,s*(0.08f+0.19f*pujada),glm::vec3(1,0,0));
                const float llarg=j>0?0.56f:0.39f;
                Esfera(sh,aleta,glm::vec3(0,s*llarg*0.51f,0),glm::vec3(j>0?0.25f:0.20f,llarg*0.67f,0.13f),verd);
                Esfera(sh,aleta,glm::vec3(0,s*llarg*0.70f,0.07f),glm::vec3(0.16f,llarg*0.40f,0.075f),clar);
            }
            const float capZ=-0.23f+0.045f*std::sin(ev.tempsIdle*3.1f)*(1.0f-nedant)+0.085f*m_reaccio;
            Esfera(sh,base,glm::vec3(0.96f,0,capZ),glm::vec3(0.40f,0.26f,0.28f),verd);
            const glm::mat4 cap=glm::translate(base,glm::vec3(1.27f,0,capZ));
            Esfera(sh,cap,glm::vec3(0),glm::vec3(0.36f,0.32f,0.32f),clar);
            Esfera(sh,cap,glm::vec3(0.15f,0,-0.16f),glm::vec3(0.24f,0.23f,0.12f),verd);
            for(int s=-1;s<=1;s+=2) {
                Esfera(sh,cap,glm::vec3(0.12f,s*0.26f,0.14f),glm::vec3(0.095f,0.072f,0.11f+0.025f*m_reaccio),ull);
                Esfera(sh,cap,glm::vec3(0.15f,s*0.30f,0.18f),glm::vec3(0.027f),CColor{1,1,0.92f,1});
                Esfera(sh,cap,glm::vec3(0.32f,s*0.09f,0.015f),glm::vec3(0.025f),fosc);
            }
            Esfera(sh,base,glm::vec3(-1.06f,0,-0.37f),glm::vec3(0.27f,0.13f,0.12f),verd);
            // Estela en coordenades de l'escena: no gira amb el personatge.
            for(const auto& b:m_bombolles) if(b.vida>0 && c.radi>0.04f) {
                const float r=b.radi*(0.25f+0.75f*b.vida/0.65f);
                Esfera(sh,c.matriuBase,b.pos,glm::vec3(r),CColor{0.42f,0.81f,0.93f,1});
                Esfera(sh,c.matriuBase,b.pos+glm::vec3(0,-r*0.48f,r*0.52f),glm::vec3(r*0.30f),CColor{0.94f,0.99f,1,1});
            }
            glUniform1i(glGetUniformLocation(sh,"textur"),GL_TRUE);
        }
    private:
        struct Bombolla { glm::vec3 pos=glm::vec3(0); float vida=0, radi=0; };
        Bombolla m_bombolles[12]{};
        int m_propera=0;
        bool m_teMostra=false, m_rodant=false;
        glm::vec3 m_centreAnterior=glm::vec3(0);
        float m_tempsAnterior=0, m_yaw=0, m_direccio=0, m_velocitat=0;
        float m_reaccio=0, m_fase=0, m_emissio=0;
        static float Diferencia(float a,float b) { return std::atan2(std::sin(b-a),std::cos(b-a)); }
        static float Suau(float x) { return x*x*(3.0f-2.0f*x); }
        static void Esfera(GLuint sh,const glm::mat4& base,glm::vec3 pos,glm::vec3 radi,CColor color)
        {
            bool mat[5]={false,true,true,false,true};
            SeleccionaColorMaterial(sh,color,mat);
            glUniform1i(glGetUniformLocation(sh,"textur"),GL_FALSE);
            glUniform1i(glGetUniformLocation(sh,"modulate"),GL_TRUE);
            const glm::mat4 m=glm::scale(glm::translate(base,pos),radi*5.0f);
            glUniformMatrix4fv(glGetUniformLocation(sh,"modelMatrix"),1,GL_FALSE,&m[0][0]);
            draw_TriEBO_Object(GLU_SPHERE);
        }
        static void Escut(GLuint sh,const glm::mat4& base,float az,float elev,float r,int k)
        {
            glm::mat4 m=glm::rotate(base,az,glm::vec3(0,0,1));
            m=glm::rotate(m,1.5707963f-elev,glm::vec3(0,1,0));
            const float f=0.035f*(k%3);
            Esfera(sh,m,glm::vec3(0,0,0.965f),glm::vec3(r,r*0.85f,0.075f),CColor{0.60f+f,0.40f+f,0.15f,1});
            Esfera(sh,m,glm::vec3(0,0,1.016f),glm::vec3(r*0.63f,r*0.53f,0.038f),CColor{0.38f+f,0.25f+f,0.08f,1});
        }
    };

	ISkinBlanca* CreaClassica() { return new SkinClassica(); }
	ISkinBlanca* CreaArmadillo() { return new SkinArmadillo(); }
	ISkinBlanca* CreaPingui() { return new SkinPingui(); }
	ISkinBlanca* CreaTortuga() { return new SkinTortuga(); }

	struct EntradaRegistre
	{
		const char* nom;				// Identificador intern (ASCII); es el que es desa a skin_billar.txt
		const wchar_t* nomVisible;		// Nom al menu
		const wchar_t* descripcio;		// Descripcio al menu
		const char* preview;			// Imatge de previsualitzacio del menu
		ISkinBlanca* (*crea)();
	};

	const EntradaRegistre REGISTRE[] =
	{
		{ "Classica",  L"NORMAL",    L"",
		  ".\\objectes\\skins\\classica\\preview.png",  CreaClassica  },
		{ "Armadillo", L"ARMADILLO", L"",
		  ".\\objectes\\skins\\armadillo\\preview.png", CreaArmadillo },
		{ "Pingui", L"PINGU\x00CD", L"",
		  ".\\objectes\\skins\\pingui\\preview.png", CreaPingui },
		{ "Tortuga", L"TORTUGA", L"Amaga el cap i roda amb la closca",
		  ".\\objectes\\skins\\tortuga\\preview.png", CreaTortuga },
	};

	const char* const FITXER_PREFERENCIA = "skin_billar.txt";
	const int N_SKINS = (int)(sizeof(REGISTRE) / sizeof(REGISTRE[0]));
}

/* ------------------------------------------------------------------------- */
/*                        CONTROLADOR (MAQUINA D'ESTATS)                     */
/* ------------------------------------------------------------------------- */

ControladorSkinBlanca::ControladorSkinBlanca()
	: m_skins(N_SKINS, (ISkinBlanca*)NULL), m_estatCarrega(N_SKINS, 0)
{
}

int ControladorSkinBlanca::NumSkins() { return N_SKINS; }

const char* ControladorSkinBlanca::NomSkin(int index)
{
	return (index >= 0 && index < N_SKINS) ? REGISTRE[index].nom : "";
}

const wchar_t* ControladorSkinBlanca::NomVisibleSkin(int index)
{
	return (index >= 0 && index < N_SKINS) ? REGISTRE[index].nomVisible : L"";
}

const wchar_t* ControladorSkinBlanca::DescripcioSkin(int index)
{
	return (index >= 0 && index < N_SKINS) ? REGISTRE[index].descripcio : L"";
}

const char* ControladorSkinBlanca::PreviewSkin(int index)
{
	return (index >= 0 && index < N_SKINS) ? REGISTRE[index].preview : "";
}

void ControladorSkinBlanca::CarregaPreferencia()
{
	std::ifstream fitxer(FITXER_PREFERENCIA);
	std::string nom;
	if (!fitxer || !std::getline(fitxer, nom)) return;
	while (!nom.empty() && (nom.back() == '\r' || nom.back() == '\n' || nom.back() == ' ')) nom.pop_back();
	for (int i = 0; i < N_SKINS; ++i)
		if (nom == REGISTRE[i].nom) { m_actual = i; return; }
}

void ControladorSkinBlanca::DesaPreferencia() const
{
	std::ofstream fitxer(FITXER_PREFERENCIA, std::ios::trunc);
	if (fitxer) fitxer << REGISTRE[m_actual].nom << "\n";
}

bool ControladorSkinBlanca::SeleccionaSkin(int index)
{
	if (index < 0 || index >= N_SKINS) return false;
	if (ObteSkin(index) == NULL) return false;
	m_actual = index;
	Reinicia();
	return true;
}

ISkinBlanca* ControladorSkinBlanca::ObteSkin(int index)
{
	if (index < 0 || index >= N_SKINS) return NULL;
	if (m_estatCarrega[index] == 0)
	{
		// Els VAO nomes es poden crear amb un context OpenGL actiu.
		if (wglGetCurrentContext() == NULL) return NULL;
		ISkinBlanca* skin = REGISTRE[index].crea();
		if (skin->Carrega())
		{
			m_skins[index] = skin;
			m_estatCarrega[index] = 1;
		}
		else
		{
			skin->Allibera();
			delete skin;
			m_estatCarrega[index] = -1;
			OutputDebugStringA("VGI: no s'ha pogut carregar una skin de la bola blanca; s'usa la classica.\n");
		}
	}
	return (m_estatCarrega[index] == 1) ? m_skins[index] : NULL;
}

ISkinBlanca* ControladorSkinBlanca::SkinActiva()
{
	ISkinBlanca* skin = ObteSkin(m_actual);
	if (skin == NULL && m_actual != 0) skin = ObteSkin(0);		// Reserva: la classica
	return skin;
}

bool ControladorSkinBlanca::Carrega()
{
	return SkinActiva() != NULL;
}

void ControladorSkinBlanca::Allibera()
{
	for (size_t i = 0; i < m_skins.size(); ++i)
	{
		if (m_skins[i] != NULL)
		{
			m_skins[i]->Allibera();
			delete m_skins[i];
			m_skins[i] = NULL;
		}
		m_estatCarrega[i] = 0;
	}
}

void ControladorSkinBlanca::Entra(EstatSkinBlanca nou)
{
	// En comencar a apuntar des del repos, es fixa cap on es gira.
	if (nou == EstatSkinBlanca::Curling && m_estat == EstatSkinBlanca::Idle) m_capturaApuntat = true;
	// En acabar el torn, en desenrotllar-se torna a mirar cap a la camera (tal com esta en aquell moment).
	if (nou == EstatSkinBlanca::Uncurling && m_estat == EstatSkinBlanca::Rolling) m_capturaBase = true;
	m_estat = nou;
	m_tempsEstat = 0.0f;
}

void ControladorSkinBlanca::Reinicia()
{
	m_estat = EstatSkinBlanca::Idle;
	m_plec = 0.0f;
	m_tempsEstat = 0.0f;
	m_capturaBase = true;			// La skin mirara cap a la camera des del primer dibuix
	m_capturaApuntat = true;
}

void ControladorSkinBlanca::TickIdle(float dt)
{
	if (dt > 0.0f) m_tempsIdle += dt;
}

void ControladorSkinBlanca::Actualitza(const IntencioSkinBlanca& in, float dt)
{
	if (dt < 0.0f) dt = 0.0f;
	m_tempsIdle += dt;

	// Bola embocada: l'skin es queda tal com estava (s'enfonsa a la tronera) fins que
	// la bola es recol.loqui o es reiniciï la partida, que crida Reinicia().
	if (!in.blancaViva) return;

	m_tempsEstat += dt;

	ISkinBlanca* skin = SkinActiva();
	const float durEnrotlla = (std::max)(0.01f, skin != NULL ? skin->DuradaEnrotllat() : 0.22f);
	const float durDesenrotlla = (std::max)(0.01f, skin != NULL ? skin->DuradaDesenrotllat() : 0.30f);

	// "Apuntar" = el jugador manté premut el botó/espai, o el tac ja ha sortit i encara no ha colpejat.
	const bool apuntar = in.apuntant || in.tirEnProces;

	switch (m_estat)
	{
	case EstatSkinBlanca::Idle:
		if (in.rodant) { m_plec = 1.0f; Entra(EstatSkinBlanca::Rolling); }		// Seguretat: tir sense passar per apuntar
		else if (apuntar) Entra(EstatSkinBlanca::Curling);
		break;

	case EstatSkinBlanca::Curling:
		if (in.rodant) { m_plec = 1.0f; Entra(EstatSkinBlanca::Rolling); break; }	// Cop molt rapid: ja es bola
		if (!apuntar) { Entra(EstatSkinBlanca::Uncurling); break; }					// Apuntat cancel.lat
		m_plec += dt / durEnrotlla;
		if (m_plec >= 1.0f) { m_plec = 1.0f; Entra(EstatSkinBlanca::BallReady); }
		break;

	case EstatSkinBlanca::BallReady:
		if (in.rodant) Entra(EstatSkinBlanca::Rolling);
		else if (!apuntar) Entra(EstatSkinBlanca::Uncurling);						// Apuntat cancel.lat
		break;

	case EstatSkinBlanca::Rolling:
		if (!in.rodant) Entra(EstatSkinBlanca::Uncurling);							// El torn s'ha resolt
		break;

	case EstatSkinBlanca::Uncurling:
		if (in.rodant) { m_plec = 1.0f; Entra(EstatSkinBlanca::Rolling); break; }
		if (apuntar) { Entra(EstatSkinBlanca::Curling); break; }					// Torna a apuntar: s'enrotlla des d'on era
		m_plec -= dt / durDesenrotlla;
		if (m_plec <= 0.0f) { m_plec = 0.0f; Entra(EstatSkinBlanca::Idle); }
		break;
	}
}

bool ControladorSkinBlanca::Dibuixa(GLuint sh_programID, const ContextVisualBlanca& ctx)
{
	ISkinBlanca* skin = SkinActiva();
	if (skin == NULL) return false;

	// Orientacions fixades (no segueixen la camera mentre el jugador apunta):
	//  - yawBase: mirant cap a la camera. La camera de tir es darrere de la bola, aixi que el nas apunta cap a la direccio contraria al tac.
	//  - yawApuntat: la direccio cap on s'apunta, en el moment de comencar a apuntar.
	if (m_capturaBase) { m_yawBase = ctx.angleApuntat + 3.14159265f; m_capturaBase = false; }
	if (m_capturaApuntat) { m_yawApuntat = ctx.angleApuntat; m_capturaApuntat = false; }

	EstatVisualSkin ev;
	ev.yawBase = m_yawBase;
	ev.yawApuntat = m_yawApuntat;
	ev.estat = m_estat;
	ev.plec = m_plec;
	ev.tempsIdle = m_tempsIdle;
	ev.tempsEstat = m_tempsEstat;
	skin->Dibuixa(sh_programID, ev, ctx);
	return true;
}
