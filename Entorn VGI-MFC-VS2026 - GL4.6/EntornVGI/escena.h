//******** PRACTICA VISUALITZACI? GR?FICA INTERACTIVA (Escola Enginyeria - UAB)
//******** Entorn b?sic VS2026 MULTIFINESTRA amb OpenGL 4.6, interf?cie MFC i llibreries GLM
//******** Ferran Poveda, Marc Vivet, Carme Juli?, D?bora Gil, Enric Mart? G?dia (Setembre 2026)
// escena.h : interface de escena.cpp

#ifndef GLSOURCE_H
#define GLSOURCE_H

// Entorn VGI: OBJECTE OBJ. Include per la definici? de l'objecte Obj_OBJ
#include "objLoader.h"
#include "FutbolBillar.h"	
#include "SkinBolaBlanca.h"

/* ------------------------------------------------------------------------- *
 *                            Funcions de les escenes                        *
 * ------------------------------------------------------------------------- */

void dibuixa_Eixos(GLuint ax_programID, bool eix, GLuint axis_Id, CMask3D reixa, CPunt3D hreixa, glm::mat4 MatriuProjeccio, glm::mat4 MatriuVista);

void dibuixa_Skybox(GLuint sk_programID, GLuint cmTexture, char eix_Polar, glm::mat4 MatriuProjeccio, glm::mat4 MatriuVista);

struct PrediccioTirBillar
{
	int troneraNegra = -1; // Classic only; independent of aiming prediction.
	bool activa = false;
	bool hiHaContacte = false;
	bool contacteCorrecte = false;
	// La guia d entrada acaba al centre de la bola fantasma (posicio de la blanca a l impacte).
	glm::vec2 iniciAproximacio = glm::vec2(0.0f);
	glm::vec2 finalAproximacio = glm::vec2(0.0f);
	glm::vec2 centreFantasma = glm::vec2(0.0f);
	// Tram independent de la bola objectiu: sempre comenca al seu centre.
	glm::vec2 iniciSortida = glm::vec2(0.0f);
	glm::vec2 finalSortida = glm::vec2(0.0f);
	// Tram curt de desviacio de la blanca des de la vora de la bola fantasma.
	bool hiHaDesviacioBlanca = false;
	glm::vec2 iniciDesviacioBlanca = glm::vec2(0.0f);
	glm::vec2 finalDesviacioBlanca = glm::vec2(0.0f);
};


// VGI_ESCACS_GRAELLA_V513: dimensions comunes del dibuix i la formacio inicial.
inline float PasCasellaEscacs(bool blender) { return blender ? 0.53f : 0.58f; }

// Entorn VGI: dibuixa_EscenaGL -> Dibuix de l'escena GL
void dibuixa_EscenaGL(GLuint sh_programID, bool eix, GLuint axis_Id, CMask3D reixa, CPunt3D hreixa, char objecte, CColor col_object,
	bool sw_mat[5],
	bool textur, GLuint texturID[NUM_MAX_TEXTURES], bool textur_map, bool flagInvertY,
	int nptsU, CPunt3D PC_u[MAX_PATCH_CORBA], GLfloat pasCS, bool sw_PC, bool dib_TFrenet,
	COBJModel* objecteOBJ,
	glm::mat4 MatriuTG, GLuint texturesBoles[16],
	float posicioBolaBlancaX, float posicioBolaBlancaY, glm::mat4 rotacioBolaBlanca,
	bool bolaBlancaActiva, const glm::vec2 posicioBolesColor[15],
	const glm::mat4 rotacioBolesColor[15], const bool bolesColorActives[15], float angleTac, float desplacamentTac, bool mostrarTac, const float enfonsamentTronera[16], bool mostrarLiniaBlanca, COBJModel* taulaOBJ, bool modeEscacs, const FutbolBillar* futbol, bool mostrarTacFutbol,
	const PrediccioTirBillar* prediccioTir = NULL, ControladorSkinBlanca* skinBlanca = NULL, bool maEscacs = false, int tornEscacs = 1, bool superiorEscacs = false, COBJModel* tacOBJ = nullptr);

// Entorn VGI: dibuixa -> Funci? que dibuixa objectes simples de la llibreria GLUT segons obj
void dibuixa(GLuint sh_programID, char obj, glm::mat4 MatriuTG,
	GLuint texturesBoles[16], float posicioBolaBlancaX, float posicioBolaBlancaY,
	glm::mat4 rotacioBolaBlanca, bool bolaBlancaActiva,
	const glm::vec2 posicioBolesColor[15], const glm::mat4 rotacioBolesColor[15],
	const bool bolesColorActives[15], float angleTac, float desplacamentTac, bool mostrarTac, const float enfonsamentTronera[16], bool mostrarLiniaBlanca, COBJModel* taulaOBJ, bool modeEscacs, const FutbolBillar* futbol, bool mostrarTacFutbol,
	const PrediccioTirBillar* prediccioTir = NULL, ControladorSkinBlanca* skinBlanca = NULL, bool maEscacs = false, int tornEscacs = 1, bool superiorEscacs = false, COBJModel* tacOBJ = nullptr);

// Entorn VGI: Objecte Arc
void arc(GLuint sh_programID, glm::mat4 MatriuTG, bool sw_mat[5]);

//oid sea(GLint shaderId, glm::mat4 MatriuVista, glm::mat4 MatriuTG, CColor colorM);
CVAO loadSea_VAO(CColor colorM);

// Entorn VGI: Tie (Nau enemiga Star Wars) - Objecte fet per alumnes.
void tie(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);
void Alas(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);
void Motor(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);
void Canon(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);
void Cuerpo(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);
void Cabina(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5]);

#endif