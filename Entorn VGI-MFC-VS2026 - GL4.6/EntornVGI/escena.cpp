//******** PRACTICA VISUALITZACI? GR?FICA INTERACTIVA (Escola Enginyeria - UAB)
//******** Entorn b?sic VS2026 MULTIFINESTRA amb OpenGL 4.6, interf?cie MFC i llibreries GLM
//******** Ferran Poveda, Marc Vivet, Carme Juli?, D?bora Gil, Enric Mart? G?dia (Setembre 2026)
// escena.cpp : Aqui es on ha d'anar el codi de les funcions que 
//              dibuixin les escenes.
//
//    Versi? 2.0:	- Objectes Cub, Esfera, Tetera (primitives libreria GLUT)
//
//	  Versi? 2.2:	- Objectes Cub, Esfera, Tetera definides en fitxer font glut_geometry amb altres primitives GLUT
//
//	  Versi? 2.5:	- Objectes cubRGB i Tie (nau Star Wars fet per alumnes)
//

#include "pch.h"
#include "material.h"
#include "visualitzacio.h"
#include "escena.h"
#include <cmath>
#include <cstring>
#include <vector>
#include <algorithm>
#include <glm/gtc/quaternion.hpp>

// Prototip previ de dibuixa perqu? pugui rebre l'array de textures
void dibuixa(GLuint sh_programID, char obj, glm::mat4 MatriuTG,
	GLuint texturesBoles[16], float posicioBolaBlancaX, float posicioBolaBlancaY,
	glm::mat4 rotacioBolaBlanca, bool bolaBlancaActiva,
	const glm::vec2 posicioBolesColor[15], const glm::mat4 rotacioBolesColor[15],
	const bool bolesColorActives[15], float angleTac, float desplacamentTac, bool mostrarTac, const float enfonsamentTronera[16], bool mostrarLiniaBlanca, COBJModel* taulaOBJ, bool modeEscacs, const FutbolBillar* futbol, bool mostrarTacFutbol,
	const PrediccioTirBillar* prediccioTir, ControladorSkinBlanca* skinBlanca, bool maEscacs, int tornEscacs, bool superiorEscacs, COBJModel* tacOBJ);

// Dibuixa Eixos Coordenades M?n i Reixes, activant un shader propi.
void dibuixa_Eixos(GLuint ax_programID, bool eix, GLuint axis_Id, CMask3D reixa, CPunt3D hreixa,
	glm::mat4 MatriuProjeccio, glm::mat4 MatriuVista)
{
	// Visualitzaci? Eixos Coordenades M?n
	glUseProgram(ax_programID);

	// Pas Matrius Projecci? i Vista Vista a shader
	glUniformMatrix4fv(glGetUniformLocation(ax_programID, "projectionMatrix"), 1, GL_FALSE, &MatriuProjeccio[0][0]);
	glUniformMatrix4fv(glGetUniformLocation(ax_programID, "viewMatrix"), 1, GL_FALSE, &MatriuVista[0][0]);

	// Attribute Locations must be setup before calling glLinkProgram()
	glBindAttribLocation(ax_programID, 0, "in_Vertex"); // V?rtexs
	glBindAttribLocation(ax_programID, 1, "in_Color");	// Color

	//  Dibuix dels eixos
	if (eix) draw_Eixos(axis_Id);
}

// Dibuixa Skybox en forma de Cub, activant un shader propi.
void dibuixa_Skybox(GLuint sk_programID, GLuint cmTexture, char eix_Polar, glm::mat4 MatriuProjeccio, glm::mat4 MatriuVista)
{
	glm::mat4 ModelMatrix(1.0);

	glDepthFunc(GL_LEQUAL);  // change depth function so depth test passes when values are equal to depth buffer's content

	// Activaci? shader per a cub skybox
	glUseProgram(sk_programID);

	// Pas Matrius Projecci? i Vista a shader
	glUniformMatrix4fv(glGetUniformLocation(sk_programID, "projectionMatrix"), 1, GL_FALSE, &MatriuProjeccio[0][0]);
	glUniformMatrix4fv(glGetUniformLocation(sk_programID, "viewMatrix"), 1, GL_FALSE, &MatriuVista[0][0]);

	// Rotar skyBox per a orientar sobre eix superior Z o X en Vista Esf?rica (POLARX, POLARY, POLARZ)
	if (eix_Polar == POLARZ) ModelMatrix = glm::rotate(ModelMatrix, radians(90.0f), vec3(1.0f, 0.0f, 0.0f));
	else if (eix_Polar == POLARX) ModelMatrix = glm::rotate(ModelMatrix, radians(-90.0f), vec3(0.0f, 0.0f, 1.0f));

	// Escalar Cub Skybox a 5000 per encabir objectes escena a l'interior
	ModelMatrix = glm::scale(ModelMatrix, vec3(5000.0f, 5000.0f, 5000.0f));		//glScaled(5000.0, 5000.0, 5000.0);
	glUniformMatrix4fv(glGetUniformLocation(sk_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);

	// Activar textura cubemaps del Skybox per encabir objectes escena
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cmTexture);

	// Attribute Locations must be setup before calling glLinkProgram()
	glBindAttribLocation(sk_programID, 0, "in_Vertex"); // V?rtexs

	//  Dibuix del Skybox
	drawCubeSkybox();

	glDepthFunc(GL_LESS); // set depth function back to default
}


// dibuixa_EscenaGL: Dibuix de l'escena amb comandes GL
// VGI_AULA_UAB_V2: laboratori immersiu de la UAB. 4 parets i sostre fora de la camera superior.

// Només afecta la geometria del decorat: la taula Blender, la fisica i el HUD son independents.

static GLuint UAB_CarregaTextura(const char* fitxer)

{

	return static_cast<GLuint>(loadIMA_SOIL(fitxer));

}



static void UAB_Cub(GLuint sh, const glm::mat4& base,

	const glm::vec3& pos, const glm::vec3& mida,

	float r, float g, float b, bool llum = false)

{

	CColor color = { r, g, b, 1.0f };

	bool material[5] = { llum, true, !llum, false, true };

	SeleccionaColorMaterial(sh, color, material);

	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);

	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);

	glm::mat4 model = glm::scale(glm::translate(base, pos), mida);

	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &model[0][0]);

	draw_TriEBO_Object(GLUT_CUBE);

}



// Plano 3D amb UV explicites. Invertim nomes V: l'OBJ/OpenGL rebia la imatge

// amb l'origen vertical oposat; aixo feia que 'VGI' es llegis cap per avall.

static void UAB_Panell(GLuint sh, const glm::mat4& base, GLuint textura,

	const glm::vec3& origen, const glm::vec3& amplada, const glm::vec3& alcada)

{

	if (textura == 0) return;

	const glm::vec3 punts[6] = {

		origen, origen + amplada, origen + amplada + alcada,

		origen, origen + amplada + alcada, origen + alcada

	};

	const float uv[6][2] = {

		{ 0.0f,0.0f },{ 1.0f,0.0f },{ 1.0f,1.0f },

		{ 0.0f,0.0f },{ 1.0f,1.0f },{ 0.0f,1.0f }

	};

	const glm::vec3 normal = glm::normalize(glm::cross(amplada, alcada));

	GLfloat vertices[6 * 12] = {};

	for (int i = 0; i < 6; ++i)

	{

		const int k = i * 12;

		vertices[k] = punts[i].x;

		vertices[k + 1] = punts[i].y;

		vertices[k + 2] = punts[i].z;

		vertices[k + 3] = 1.0f;

		vertices[k + 4] = 1.0f;

		vertices[k + 5] = 1.0f;

		vertices[k + 6] = 1.0f;

		vertices[k + 7] = normal.x;

		vertices[k + 8] = normal.y;

		vertices[k + 9] = normal.z;

		vertices[k + 10] = uv[i][0];

		vertices[k + 11] = 1.0f - uv[i][1];

	}

	static GLuint vao = 0, vbo = 0;

	if (vao == 0)

	{

		glGenVertexArrays(1, &vao);

		glGenBuffers(1, &vbo);

		glBindVertexArray(vao);

		glBindBuffer(GL_ARRAY_BUFFER, vbo);

		const GLsizei stride = static_cast<GLsizei>(12 * sizeof(GLfloat));

		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));

		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(GLfloat)));

		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(7 * sizeof(GLfloat)));

		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(10 * sizeof(GLfloat)));

		glEnableVertexAttribArray(0);

		glEnableVertexAttribArray(1);

		glEnableVertexAttribArray(2);

		glEnableVertexAttribArray(3);

	}

	else

	{

		glBindVertexArray(vao);

		glBindBuffer(GL_ARRAY_BUFFER, vbo);

	}

	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, 0);

	CColor blanc = { 1.0f, 1.0f, 1.0f, 1.0f };

	bool material[5] = { false, true, true, false, true };

	SeleccionaColorMaterial(sh, blanc, material);

	glActiveTexture(GL_TEXTURE0);

	glBindTexture(GL_TEXTURE_2D, textura);

	glUniform1i(glGetUniformLocation(sh, "texture0"), 0);

	glUniform1i(glGetUniformLocation(sh, "textur"), GL_TRUE);

	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_FALSE);

	glUniform1i(glGetUniformLocation(sh, "flag_invert_y"), GL_FALSE);

	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &base[0][0]);

	const GLboolean culling = glIsEnabled(GL_CULL_FACE);

	glDisable(GL_CULL_FACE);

	glDrawArrays(GL_TRIANGLES, 0, 6);

	if (culling) glEnable(GL_CULL_FACE);

	glBindVertexArray(0);

	glBindTexture(GL_TEXTURE_2D, 0);

	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);

	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);

}



// Estacio amb monitor realista: marc, pantalla amb editor de codi 3D, suport,

// teclat tecla a tecla, portatil, sobre de noguera i cadira amb base de cinc radis.

static void UAB_Estacio(GLuint sh, const glm::mat4& base,

	GLuint monitor, GLuint fusta, float x, float y, float costat)

{

	const float s = costat;

	const float aluR = 0.30f, aluG = 0.37f, aluB = 0.40f;

	UAB_Cub(sh, base, glm::vec3(x, y, -1.32f), glm::vec3(1.85f, 0.99f, 0.12f), 0.35f, 0.25f, 0.19f);

	UAB_Panell(sh, base, fusta, glm::vec3(x - 0.91f, y - 0.475f, -1.255f),

		glm::vec3(1.82f, 0.0f, 0.0f), glm::vec3(0.0f, 0.95f, 0.0f));

	for (int ix = -1; ix <= 1; ix += 2)

		for (int iy = -1; iy <= 1; iy += 2)

			UAB_Cub(sh, base, glm::vec3(x + ix * 0.77f, y + iy * 0.35f, -1.86f),

				glm::vec3(0.085f, 0.085f, 1.13f), aluR, aluG, aluB);

	// Computer: panell prim amb base i bisell real; pantalla cap a la taula.

	UAB_Cub(sh, base, glm::vec3(x, y + s * 0.15f, -0.79f),

		glm::vec3(1.20f, 0.075f, 0.77f), 0.08f, 0.11f, 0.14f);

	UAB_Cub(sh, base, glm::vec3(x, y + s * 0.10f, -0.79f),

		glm::vec3(1.13f, 0.012f, 0.71f), 0.19f, 0.23f, 0.27f);

	if (s > 0.0f)

		UAB_Panell(sh, base, monitor, glm::vec3(x - 0.55f, y + s * 0.088f, -1.125f),

			glm::vec3(1.10f, 0, 0), glm::vec3(0, 0, 0.665f));

	else

		UAB_Panell(sh, base, monitor, glm::vec3(x + 0.55f, y + s * 0.088f, -1.125f),

			glm::vec3(-1.10f, 0, 0), glm::vec3(0, 0, 0.665f));

	UAB_Cub(sh, base, glm::vec3(x, y + s * 0.19f, -1.20f),

		glm::vec3(0.075f, 0.12f, 0.20f), aluR, aluG, aluB);

	UAB_Cub(sh, base, glm::vec3(x, y + s * 0.19f, -1.24f),

		glm::vec3(0.36f, 0.26f, 0.03f), aluR, aluG, aluB);

	UAB_Cub(sh, base, glm::vec3(x, y - s * 0.27f, -1.224f),

		glm::vec3(0.97f, 0.35f, 0.035f), 0.10f, 0.13f, 0.15f);

	for (int row = 0; row < 3; ++row)

		for (int key = 0; key < 12; ++key)

			UAB_Cub(sh, base,

				glm::vec3(x - 0.42f + key * 0.076f, y - s * (0.39f - row * 0.100f), -1.199f),

				glm::vec3(0.056f, 0.061f, 0.013f), 0.32f, 0.36f, 0.38f);

	UAB_Cub(sh, base, glm::vec3(x + 0.72f, y - s * 0.23f, -1.206f),

		glm::vec3(0.12f, 0.19f, 0.027f), 0.14f, 0.17f, 0.19f);

	// Cadira d'oficina amb seient, respatller i estructura fina.

	const float cy = y - s * 1.20f;

	UAB_Cub(sh, base, glm::vec3(x, cy, -1.79f),

		glm::vec3(0.66f, 0.68f, 0.135f), 0.18f, 0.25f, 0.31f);

	UAB_Cub(sh, base, glm::vec3(x, cy - s * 0.34f, -1.35f),

		glm::vec3(0.69f, 0.12f, 0.84f), 0.21f, 0.29f, 0.34f);

	UAB_Cub(sh, base, glm::vec3(x, cy, -2.08f),

		glm::vec3(0.075f, 0.075f, 0.57f), aluR, aluG, aluB);

	for (int j = -2; j <= 2; ++j)

	{

		const bool vertical = (j % 2 == 0);

		UAB_Cub(sh, base, glm::vec3(x + j * 0.14f, cy + (j % 2) * 0.17f, -2.39f),

			glm::vec3(vertical ? 0.33f : 0.20f, vertical ? 0.055f : 0.24f, 0.045f), aluR, aluG, aluB);

	}

	for (int ix = -1; ix <= 1; ix += 2)

		UAB_Cub(sh, base, glm::vec3(x + ix * 0.36f, cy, -1.60f),

			glm::vec3(0.060f, 0.55f, 0.045f), aluR, aluG, aluB);

}



static void UAB_Planta(GLuint sh, const glm::mat4& base, float x, float y)

{

	UAB_Cub(sh, base, glm::vec3(x, y, -2.21f), glm::vec3(0.51f, 0.51f, 0.60f), 0.34f, 0.31f, 0.25f);

	UAB_Cub(sh, base, glm::vec3(x, y, -1.43f), glm::vec3(0.08f, 0.08f, 1.12f), 0.27f, 0.39f, 0.24f);

	for (int j = -2; j <= 2; ++j)

	{

		UAB_Cub(sh, base, glm::vec3(x + j * 0.25f, y - 0.20f, -0.79f + j * 0.06f),

			glm::vec3(0.44f, 0.14f, 0.08f), 0.19f, 0.47f, 0.31f);

		UAB_Cub(sh, base, glm::vec3(x + j * 0.19f, y + 0.18f, -0.69f + j * 0.08f),

			glm::vec3(0.31f, 0.15f, 0.06f), 0.23f, 0.53f, 0.34f);

	}

}



static void EscacsForma(GLuint sh, const glm::mat4& base, glm::vec3 pos, glm::vec3 escala, CColor c, int tipus) {
	bool mat[5] = { false,true,true,true,true };
	SeleccionaColorMaterial(sh, c, mat);
	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
	glm::mat4 m = glm::scale(glm::translate(base, pos), escala);
	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &m[0][0]);
	if (tipus == 0) draw_TriEBO_Object(GLUT_CUBE); else draw_TriEBO_Object(GLU_SPHERE);
}
// VGI_ESCACS_MODELS_V512: original proportions, restrained contrast.
static void EscacsPeca(GLuint sh, const glm::mat4& base, int tipus, bool blanca) {
	const CColor c = blanca ? CColor{ 0.94f,0.89f,0.77f,1 } : CColor{ 0.075f,0.10f,0.16f,1 };
	const CColor detall = blanca ? CColor{ 0.68f,0.49f,0.20f,1 } : CColor{ 0.40f,0.61f,0.76f,1 };
	const CColor orC = { 0.66f,0.52f,0.30f,1 };
	const CColor vora = blanca ? CColor{ 0.14f,0.13f,0.12f,1 } : CColor{ 0.78f,0.77f,0.70f,1 };
	auto e = [&](float x, float y, float z, float a, float b, float h, CColor col) {
		EscacsForma(sh, base, glm::vec3(x, y, z), glm::vec3(a, b, h) * 2.5f, col, 1);
		};
	auto cub = [&](float x, float y, float z, float a, float b, float h, CColor col) {
		EscacsForma(sh, base, glm::vec3(x, y, z), glm::vec3(a, b, h), col, 0);
		};
	auto disc = [&](float z, float r, float h, CColor col) {
		bool mat[5] = { false,true,true,true,true };
		SeleccionaColorMaterial(sh, col, mat);
		glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
		glm::mat4 m = glm::scale(glm::translate(base, glm::vec3(0, 0, z)), glm::vec3(r, r, h));
		glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &m[0][0]);
		draw_TriEBO_Object(GLUT_CYLINDER);
		};
	disc(0.003f, 0.110f, 0.012f, vora);
	disc(0.015f, 0.103f, 0.014f, c); disc(0.029f, 0.098f, 0.010f, detall);
	e(0, 0, 0.065f, 0.183f, 0.183f, 0.065f, c);
	const float h = tipus == 0 ? 0.176f : tipus == 2 ? 0.217f : tipus == 4 ? 0.265f : tipus == 5 ? 0.285f : 0.23f;
	e(0, 0, (h + 0.08f) * 0.5f, tipus == 2 ? 0.139f : 0.113f, tipus == 2 ? 0.139f : 0.113f, h - 0.058f, c);
	disc(h - 0.018f, 0.078f, 0.018f, detall);
	if (tipus == 0) { e(0, 0, h + 0.050f, 0.107f, 0.107f, 0.108f, c); }
	else if (tipus == 1) {
		e(0, 0, h + 0.065f, 0.101f, 0.101f, 0.148f, c);
		glm::mat4 m = glm::rotate(base, 0.0f, glm::vec3(0, 0, 1));
		m = glm::translate(m, glm::vec3(0, 0, h + 0.072f)); m = glm::rotate(m, 0.58f, glm::vec3(0, 1, 0));
		EscacsForma(sh, m, glm::vec3(0.047f, 0, 0), glm::vec3(0.009f, 0.052f, 0.092f), detall, 0);
		e(0, 0, h + 0.146f, 0.036f, 0.036f, 0.036f, detall);
	}
	else if (tipus == 2) {
		disc(h, 0.083f, 0.060f, c); disc(h + 0.051f, 0.094f, 0.024f, detall);
		for (int k = 0; k < 6; ++k) {
			float a = k * 1.04719755f;
			glm::mat4 m = glm::rotate(base, a, glm::vec3(0, 0, 1));
			EscacsForma(sh, m, glm::vec3(0.071f, 0, h + 0.084f), glm::vec3(0.043f, 0.038f, 0.046f), c, 0);
		}
	}
	else if (tipus == 3) {
		e(-0.027f, 0, h + 0.045f, 0.108f, 0.112f, 0.16f, c);
		e(0.031f, 0, h + 0.104f, 0.135f, 0.096f, 0.095f, c);
		e(0.069f, 0, h + 0.073f, 0.075f, 0.084f, 0.058f, c);
		for (int s = -1; s <= 1; s += 2) {
			cub(-0.016f, s * 0.029f, h + 0.157f, 0.025f, 0.022f, 0.052f, c);
			e(0.036f, s * 0.046f, h + 0.116f, 0.018f, 0.011f, 0.018f, detall);
		}
		e(-0.074f, 0, h + 0.063f, 0.036f, 0.082f, 0.152f, detall);
	}
	else if (tipus == 4 || tipus == 5) {
		e(0, 0, h + 0.044f, 0.145f, 0.145f, 0.100f, c);
		disc(h + 0.062f, 0.085f, 0.019f, orC);
		for (int k = 0; k < 6; ++k) {
			float a = k * 1.04719755f;
			e(0.063f * std::cos(a), 0.063f * std::sin(a), h + 0.098f, 0.033f, 0.033f, 0.068f, orC);
		}
		if (tipus == 4) e(0, 0, h + 0.129f, 0.062f, 0.062f, 0.062f, c);
		else { cub(0, 0, h + 0.153f, 0.030f, 0.030f, 0.085f, c); cub(0, 0, h + 0.168f, 0.080f, 0.030f, 0.023f, c); }
	}
}
// VGI_ESCACS_SPRITES_V514: pictogrames plans amb alfa, sense llum 3D.
// La posicio i l'escala venen de la mateixa matriu de la peca fisica.
static bool EscacsSprite2D(GLuint sh, const glm::mat4& base, int tipus, bool blanca) {
	if (tipus < 0 || tipus > 5) return false;
	static GLuint programa = 0, vao = 0, vbo = 0, textures[12] = {};
	static bool error = false;
	if (error) return false;
	const GLint locP = glGetUniformLocation(sh, "projectionMatrix");
	const GLint locV = glGetUniformLocation(sh, "viewMatrix");
	if (locP < 0 || locV < 0) return false;
	GLint programaAnt = 0, vaoAnt = 0, vboAnt = 0, unitatAnt = 0, texAnt = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &programaAnt);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vaoAnt);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vboAnt);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &unitatAnt);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &texAnt);
	if (!programa) {
		const char* vs = R"GLSL(#version 330 core
layout(location=0) in vec2 pos;
layout(location=1) in vec2 uv;
uniform mat4 mvp;
out vec2 texcoord;
void main(){texcoord=uv; gl_Position=mvp*vec4(pos,0.0,1.0);}
)GLSL";
		const char* fs = R"GLSL(#version 330 core
in vec2 texcoord;
uniform sampler2D sprite;
out vec4 color;
void main(){vec4 c=texture(sprite,texcoord); if(c.a<0.45) discard; color=vec4(c.rgb,1.0);}
)GLSL";
		GLuint shaders[2] = { glCreateShader(GL_VERTEX_SHADER),glCreateShader(GL_FRAGMENT_SHADER) };
		const char* src[2] = { vs,fs };
		bool ok = true;
		for (int i = 0; i < 2; ++i) {
			glShaderSource(shaders[i], 1, &src[i], nullptr); glCompileShader(shaders[i]);
			GLint compilat = 0; glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &compilat);
			if (!compilat) ok = false;
		}
		if (ok) {
			programa = glCreateProgram();
			glAttachShader(programa, shaders[0]); glAttachShader(programa, shaders[1]);
			glLinkProgram(programa); GLint enllacat = 0;
			glGetProgramiv(programa, GL_LINK_STATUS, &enllacat); ok = enllacat != 0;
		}
		for (int i = 0; i < 2; ++i) glDeleteShader(shaders[i]);
		if (!ok) {
			if (programa) glDeleteProgram(programa); programa = 0; error = true;
			OutputDebugStringA("VGI: shader de sprites no disponible; peces 3D de reserva.\n");
			glBindTexture(GL_TEXTURE_2D, texAnt); glActiveTexture(unitatAnt); return false;
		}
		// SOIL carrega la primera fila de la imatge a v=0: invertim la V del quad.
		const GLfloat quad[] = { -.5f,-.5f,0,1, .5f,-.5f,1,1,
			-.5f,.5f,0,0, .5f,.5f,1,0 };
		glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
		glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), nullptr);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), reinterpret_cast<void*>(2 * sizeof(GLfloat)));
		glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
	}
	const int idx = (blanca ? 0 : 6) + tipus;
	if (!textures[idx]) {
		const char* noms[12] = {
			"textures/escacs2d_w_p.png","textures/escacs2d_w_b.png","textures/escacs2d_w_r.png",
			"textures/escacs2d_w_n.png","textures/escacs2d_w_q.png","textures/escacs2d_w_k.png",
			"textures/escacs2d_b_p.png","textures/escacs2d_b_b.png","textures/escacs2d_b_r.png",
			"textures/escacs2d_b_n.png","textures/escacs2d_b_q.png","textures/escacs2d_b_k.png" };
		GLint id = loadIMA_SOIL(noms[idx]);
		if (id > 0) textures[idx] = static_cast<GLuint>(id);
	}
	if (!textures[idx]) {
		glBindVertexArray(vaoAnt); glBindBuffer(GL_ARRAY_BUFFER, vboAnt);
		glBindTexture(GL_TEXTURE_2D, texAnt); glActiveTexture(unitatAnt); return false;
	}
	glm::mat4 proj(1.0f), vista(1.0f);
	glGetUniformfv(sh, locP, &proj[0][0]); glGetUniformfv(sh, locV, &vista[0][0]);
	// La icona no ocupa una casella sencera, i no modifica cap radi fisic.
	const glm::mat4 model = glm::scale(glm::translate(base, glm::vec3(0, 0, 0.035f)), glm::vec3(0.54f, 0.54f, 1));
	const glm::mat4 mvp = proj * vista * model;
	const GLboolean cull = glIsEnabled(GL_CULL_FACE);
	glDisable(GL_CULL_FACE); glUseProgram(programa); glBindVertexArray(vao);
	glUniformMatrix4fv(glGetUniformLocation(programa, "mvp"), 1, GL_FALSE, &mvp[0][0]);
	glUniform1i(glGetUniformLocation(programa, "sprite"), 0);
	glBindTexture(GL_TEXTURE_2D, textures[idx]); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindTexture(GL_TEXTURE_2D, texAnt); glActiveTexture(unitatAnt);
	glBindVertexArray(vaoAnt); glBindBuffer(GL_ARRAY_BUFFER, vboAnt);
	glUseProgram(programaAnt); if (cull) glEnable(GL_CULL_FACE);
	return true;
}

static void EscacsSala(GLuint sh, const glm::mat4& b) {
	static GLuint pedra = 0, llibres = 0;
	if (!pedra) pedra = UAB_CarregaTextura("textures/escacs_marbre.jpg");
	if (!llibres) llibres = UAB_CarregaTextura("textures/escacs_biblioteca.jpg");
	auto cub = [&](float x, float y, float z, float a, float d, float h, float r, float g, float bl, bool l = false) {UAB_Cub(sh, b, glm::vec3(x, y, z), glm::vec3(a, d, h), r, g, bl, l); };
	cub(0, 0, -2.65f, 26, 18, 0.3f, 0.15f, 0.16f, 0.20f);
	UAB_Panell(sh, b, pedra, glm::vec3(-13, -9, -2.49f), glm::vec3(26, 0, 0), glm::vec3(0, 18, 0));
	for (int s = -1; s <= 1; s += 2) {
		cub(0, s * 9, 8, 26, 0.6f, 21, 0.09f, 0.11f, 0.16f);
		cub(s * 13, 0, 8, 0.6f, 18, 21, 0.09f, 0.11f, 0.16f);
		for (int k = -2; k <= 2; ++k) {
			float x = k * 4.7f;
			cub(x, s * 8.35f, 3.0f, 0.65f, 0.8f, 11, 0.24f, 0.26f, 0.31f);
			cub(x, s * 8.35f, -2.15f, 1.2f, 1.05f, 0.65f, 0.62f, 0.43f, 0.17f);
			cub(x, s * 8.35f, 8.4f, 1.15f, 1.0f, 0.6f, 0.62f, 0.43f, 0.17f);
			if (k < 2) {
				float a = x + 0.7f; cub(a + 1.65f, s * 8.65f, 0.8f, 3.3f, 0.40f, 6.2f, 0.22f, 0.12f, 0.08f);
				UAB_Panell(sh, b, llibres, glm::vec3(s > 0 ? a : a + 3.3f, s * 8.43f, -2.2f), glm::vec3(s > 0 ? 3.3f : -3.3f, 0, 0), glm::vec3(0, 0, 6.0f));
			}
		}
		for (int k = -1; k <= 1; ++k) {
			float y = k * 5.2f;
			cub(s * 12.5f, y, 3, 0.7f, 0.7f, 11, 0.27f, 0.28f, 0.33f);
			cub(s * 12.1f, y, 3, 0.08f, 0.15f, 5.2f, 0.98f, 0.72f, 0.30f, true);
		}
		cub(0, s * 8.6f, 10.0f, 25, 0.20f, 0.12f, 0.95f, 0.69f, 0.29f, true);
		cub(s * 12.6f, 0, 10.0f, 0.20f, 17, 0.12f, 0.95f, 0.69f, 0.29f, true);
		cub(s * 9.7f, 0, -2.0f, 2, 2, 1, 0.12f, 0.14f, 0.2f);
		glm::mat4 p = glm::scale(glm::translate(b, glm::vec3(s * 9.7f, 0, -1.5f)), glm::vec3(8));
		EscacsPeca(sh, p, s > 0 ? 5 : 4, s > 0);
	}
	cub(0, 0, 18.0f, 26, 18, 0.4f, 0.11f, 0.13f, 0.18f);
	for (int k = -3; k <= 3; ++k) cub(k * 3.4f, 0, 17.7f, 0.12f, 15, 0.15f, 0.88f, 0.66f, 0.35f, true);
}
static void EscacsTapet(GLuint sh, const glm::mat4& b, bool blender) {
	// VGI_ESCACS_TAPET_V513: 15 x 7 caselles quadrades, amb una casella central.
	const float pas = PasCasellaEscacs(blender);
	for (int i = -7; i <= 7; ++i) for (int j = -3; j <= 3; ++j) {
		const bool clar = (i + j) % 2 == 0;
		UAB_Cub(sh, b, glm::vec3(i * pas, j * pas, 0.152f),
			glm::vec3(pas, pas, 0.006f),
			clar ? 0.72f : 0.22f, clar ? 0.69f : 0.24f, clar ? 0.62f : 0.28f);
	}
}
// VGI_ENTORNS_SKINS_V1: decorats visuals, independents de la taula i la fisica.
static void TemaForma(GLuint sh, const glm::mat4& base, glm::vec3 pos,
	glm::vec3 mida, CColor color, bool esfera, float girZ = 0.0f, float girY = 0.0f)
{
	bool mat[5] = { false, true, true, false, true };
	SeleccionaColorMaterial(sh, color, mat);
	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);
	glm::mat4 m = glm::translate(base, pos);
	m = glm::rotate(m, girZ, glm::vec3(0, 0, 1));
	m = glm::rotate(m, girY, glm::vec3(0, 1, 0));
	// The existing sphere primitive has radius 0.2. mida specifies full size.
	m = glm::scale(m, esfera ? mida * 2.5f : mida);
	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &m[0][0]);
	draw_TriEBO_Object(esfera ? GLU_SPHERE : GLUT_CUBE);
}

// VGI_TORTUGA_PLATJA_V2 - decorat independent del billar, sense col.lisions.
static void DibuixaPlatjaTortuga(GLuint sh, const glm::mat4& base)
{
	static GLuint tex[3] = {}; static bool provat = false;
	if (!provat) {
		const char* noms[] = { "textures/vgi_platja_panorama_0.jpg","textures/vgi_platja_panorama_1.jpg","textures/vgi_platja_sorra.jpg" };
		for (int i = 0; i < 3; ++i) { const GLint id = loadIMA_SOIL(noms[i]); tex[i] = id > 0 ? static_cast<GLuint>(id) : 0; }
		provat = true;
	}
	const float z = -2.55f;
	UAB_Cub(sh, base, glm::vec3(0, 0, z - 0.22f), glm::vec3(30, 23, 0.4f), 0.84f, 0.70f, 0.45f);
	UAB_Panell(sh, base, tex[2], glm::vec3(-15, -11.5f, z), glm::vec3(30, 0, 0), glm::vec3(0, 23, 0));
	// Mar turquesa a un costat; escuma que avanca i retrocedeix suaument.
	const float temps = float(GetTickCount64() % 120000ULL) * 0.001f;
	UAB_Cub(sh, base, glm::vec3(0, 10.95f, z + 0.013f), glm::vec3(30, 1.10f, 0.025f), 0.075f, 0.56f, 0.65f);
	UAB_Cub(sh, base, glm::vec3(0, 10.12f, z + 0.019f), glm::vec3(30, 0.58f, 0.032f), 0.22f, 0.73f, 0.73f);
	UAB_Cub(sh, base, glm::vec3(0, 9.76f, z + 0.021f), glm::vec3(30, 0.18f, 0.035f), 0.67f, 0.79f, 0.65f);
	for (int i = 0; i < 30; ++i) {
		const float x = -14.5f + i;
		const float onda = 0.11f * std::sin(x * 0.68f + temps * 0.8f);
		UAB_Cub(sh, base, glm::vec3(x, 9.70f + onda, z + 0.048f), glm::vec3(1.05f, 0.065f, 0.018f), 0.90f, 0.97f, 0.88f, true);
		if (i % 2 == 0) UAB_Cub(sh, base, glm::vec3(x, 10.75f + 0.12f * std::sin(x + temps * 0.65f), z + 0.042f), glm::vec3(0.58f, 0.035f, 0.012f), 0.40f, 0.84f, 0.84f, true);
	}
	for (int s = -1; s <= 1; s += 2) {
		const float f = static_cast<float>(s);
		UAB_Cub(sh, base, glm::vec3(0, f * 11.8f, 4.4f), glm::vec3(30.5f, 0.4f, 14), 0.35f, 0.72f, 0.83f);
		UAB_Cub(sh, base, glm::vec3(f * 15.3f, 0, 4.4f), glm::vec3(0.4f, 23.4f, 14), 0.35f, 0.72f, 0.83f);
		UAB_Panell(sh, base, tex[s > 0 ? 0 : 1], glm::vec3(-f * 15, f * 11.5f, z), glm::vec3(f * 30, 0, 0), glm::vec3(0, 0, 14));
		UAB_Panell(sh, base, tex[s > 0 ? 1 : 0], glm::vec3(f * 15, f * 11.5f, z), glm::vec3(0, -f * 23, 0), glm::vec3(0, 0, 14));
		// Palmeres articulades per segments, fora de la zona de joc.
		for (int i = 0; i < 3; ++i) {
			const float x = -11.0f + 11.0f * i, y = f * (8.4f + 0.5f * (i % 2)), h = 4.4f + 0.6f * ((i + 1) % 3);
			// Ombra decorativa sobre la sorra, sense canviar les llums globals.
			TemaForma(sh, base, glm::vec3(x + 0.80f, y - 0.45f * f, z + 0.026f), glm::vec3(2.4f, 1.1f, 0.025f), CColor{ 0.56f,0.47f,0.31f,1 }, true, 0.34f * f);
			for (int j = 0; j < 10; ++j) {
				const float u = (j + 0.5f) / 10.0f;
				TemaForma(sh, base, glm::vec3(x + 0.60f * f * u * u, y, z + h * u), glm::vec3(0.52f - 0.22f * u, 0.52f - 0.22f * u, h / 10.0f + 0.06f), CColor{ 0.43f + 0.025f * (j % 2),0.28f,0.13f,1 }, true, 0, 0.15f * f * u);
			}
			const glm::vec3 cim(x + 0.60f * f, y, z + h);
			TemaForma(sh, base, cim, glm::vec3(0.55f, 0.55f, 0.48f), CColor{ 0.30f,0.40f,0.12f,1 }, true);
			for (int j = 0; j < 8; ++j) {
				const float a = j * 6.2831853f / 8 + 0.31f * i + 0.025f * std::sin(temps * 0.55f + i + j * 0.4f);
				const glm::vec3 d(std::cos(a), std::sin(a), 0);
				for (int k = 0; k < 4; ++k) {
					const float u = (k + 0.5f) / 4.0f;
					const float zz = 0.60f * std::sin(u * 3.14159265f) - 0.58f * u * u;
					TemaForma(sh, base, cim + d * (2.45f * u) + glm::vec3(0, 0, zz), glm::vec3(0.83f, 0.82f * (1 - 0.75f * u), 0.12f), CColor{ 0.15f + 0.05f * (j % 2),0.43f + 0.08f * (k % 2),0.13f,1 }, true, a, 0.28f * u);
				}
			}
			for (int k = 0; k < 3; ++k) TemaForma(sh, base, cim + glm::vec3(0.24f * std::cos(k * 2.1f), 0.24f * std::sin(k * 2.1f), -0.27f), glm::vec3(0.30f), CColor{ 0.36f,0.22f,0.09f,1 }, true);
			// Roques i vegetacio baixa, sense obstaculitzar la vista del tac.
			for (int k = 0; k < 3; ++k) TemaForma(sh, base, glm::vec3(x + 0.72f * k, y - 0.72f * f, z + 0.23f), glm::vec3(0.96f, 0.75f, 0.47f), CColor{ 0.47f + 0.05f * k,0.44f + 0.04f * k,0.37f,1 }, true, 0.5f * k);
		}
	}
	// Vegetacio tropical baixa, situada fora del camp de joc.
	for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; ++i) {
		const float x = -10.0f + 6.6f * i, y = s * 7.9f;
		for (int j = 0; j < 5; ++j) {
			const float a = 6.2831853f * j / 5.0f + 0.35f * i;
			TemaForma(sh, base, glm::vec3(x + 0.24f * std::cos(a), y + 0.24f * std::sin(a), z + 0.32f), glm::vec3(0.74f, 0.24f, 0.16f), CColor{ 0.16f + 0.025f * j,0.43f + 0.04f * (j % 3),0.15f,1 }, true, a, -0.65f);
		}
		TemaForma(sh, base, glm::vec3(x, y, z + 0.42f), glm::vec3(0.23f, 0.23f, 0.20f), CColor{ 0.90f,0.45f,0.17f,1 }, true);
	}
	// Para-sols de platja als extrems, tambe geometria 3D.
	for (int s = -1; s <= 1; s += 2) {
		const glm::vec3 centre(s * 12.5f, 0, z + 2.55f);
		// Gandules i una tauleta sota cada para-sol.
		for (int l = -1; l <= 1; l += 2) {
			glm::mat4 gandula = glm::rotate(glm::translate(base, glm::vec3(s * 11.7f, l * 1.35f, z)), s > 0 ? 3.14159265f : 0.0f, glm::vec3(0, 0, 1));
			const CColor fusta = { 0.57f,0.36f,0.18f,1 };
			const CColor tela = l > 0 ? CColor{ 0.11f,0.55f,0.65f,1 } : CColor{ 0.88f,0.41f,0.20f,1 };
			for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2)
				TemaForma(sh, gandula, glm::vec3(i * 0.64f, j * 0.32f, 0.19f), glm::vec3(0.10f, 0.10f, 0.38f), fusta, false);
			TemaForma(sh, gandula, glm::vec3(0.20f, 0, 0.39f), glm::vec3(1.14f, 0.78f, 0.10f), tela, false);
			TemaForma(sh, gandula, glm::vec3(-0.65f, 0, 0.68f), glm::vec3(0.80f, 0.78f, 0.10f), tela, false, 0, 0.78f);
			TemaForma(sh, gandula, glm::vec3(-0.87f, 0, 0.91f), glm::vec3(0.21f, 0.64f, 0.11f), CColor{ 0.93f,0.89f,0.74f,1 }, true, 0, 0.78f);
		}
		UAB_Cub(sh, base, glm::vec3(s * 13.4f, 0, z + 0.25f), glm::vec3(0.10f, 0.10f, 0.50f), 0.57f, 0.36f, 0.18f);
		TemaForma(sh, base, glm::vec3(s * 13.4f, 0, z + 0.51f), glm::vec3(0.86f, 0.86f, 0.12f), CColor{ 0.72f,0.51f,0.29f,1 }, true);
		UAB_Cub(sh, base, centre - glm::vec3(0, 0, 1.25f), glm::vec3(0.12f, 0.12f, 2.5f), 0.81f, 0.78f, 0.67f);
		for (int k = 0; k < 12; ++k) {
			const float a = k * 6.2831853f / 12;
			TemaForma(sh, base, centre + glm::vec3(0.76f * std::cos(a), 0.76f * std::sin(a), -0.15f), glm::vec3(1.68f, 0.68f, 0.16f), k % 2 ? CColor{ 0.93f,0.91f,0.74f,1 } : CColor{ 0.91f,0.35f,0.20f,1 }, true, a, 0.21f);
		}
		TemaForma(sh, base, centre + glm::vec3(0, 0, 0.07f), glm::vec3(0.35f, 0.35f, 0.18f), CColor{ 0.90f,0.79f,0.44f,1 }, true);
	}
}

static void DibuixaEntornSkin(GLuint sh, const glm::mat4& base, bool gel)
{
	static GLuint textures[2][3] = {};
	static bool provat[2] = { false, false };
	const int t = gel ? 0 : 1;
	const char* noms[2][3] = {
		{ "textures/vgi_glacera_panorama_0.jpg", "textures/vgi_glacera_panorama_1.jpg", "textures/vgi_glacera_terra.jpg" },
		{ "textures/vgi_selva_panorama_0.jpg", "textures/vgi_selva_panorama_1.jpg", "textures/vgi_selva_terra.jpg" }
	};
	if (!provat[t]) {
		for (int i = 0; i < 3; ++i) {
			GLint id = loadIMA_SOIL(noms[t][i]);
			textures[t][i] = id > 0 ? static_cast<GLuint>(id) : 0;
		}
		provat[t] = true;
	}
	const float z = -2.55f;
	const CColor terra = gel ? CColor{ 0.78f,0.88f,0.92f,1 } : CColor{ 0.34f,0.42f,0.22f,1 };
	UAB_Cub(sh, base, glm::vec3(0, 0, z - 0.22f), glm::vec3(30, 23, 0.4f), terra.r, terra.g, terra.b);
	UAB_Panell(sh, base, textures[t][2], glm::vec3(-15, -11.5f, z), glm::vec3(30, 0, 0), glm::vec3(0, 23, 0));
	// Four inward-facing landscape panels. No ceiling: overhead camera stays clear.
	for (int s = -1; s <= 1; s += 2) {
		const float f = static_cast<float>(s);
		// Solid coloured fallback behind each panel (also hides any tiny seams).
		const CColor cel = gel ? CColor{ 0.54f,0.76f,0.85f,1 } : CColor{ 0.26f,0.45f,0.29f,1 };
		UAB_Cub(sh, base, glm::vec3(0, f * 11.8f, 4.4f), glm::vec3(30.5f, 0.4f, 14.0f), cel.r, cel.g, cel.b);
		UAB_Cub(sh, base, glm::vec3(f * 15.3f, 0, 4.4f), glm::vec3(0.4f, 23.4f, 14.0f), cel.r, cel.g, cel.b);
		UAB_Panell(sh, base, textures[t][s > 0 ? 0 : 1], glm::vec3(-f * 15, f * 11.5f, z), glm::vec3(f * 30, 0, 0), glm::vec3(0, 0, 14));
		UAB_Panell(sh, base, textures[t][s > 0 ? 1 : 0], glm::vec3(f * 15, f * 11.5f, z), glm::vec3(0, -f * 23, 0), glm::vec3(0, 0, 14));
	}
	// Real 3D scenery, only at the perimeter. No decorative collision shapes.
	for (int s = -1; s <= 1; s += 2) {
		for (int i = 0; i < 5; ++i) {
			float x = -11.5f + i * 5.75f;
			float y = s * (9.2f + 0.28f * (i % 2));
			if (gel) {
				const float h = 0.85f + 0.32f * ((i + 2) % 3);
				TemaForma(sh, base, glm::vec3(x, y, z + 0.24f), glm::vec3(2.5f, 1.5f, 0.48f), CColor{ 0.89f,0.95f,0.97f,1 }, true);
				TemaForma(sh, base, glm::vec3(x - 0.28f, y, z + h * 0.5f), glm::vec3(0.75f, 0.95f, h), CColor{ 0.53f,0.80f,0.91f,1 }, false, 0.24f * i, 0.22f * s);
				TemaForma(sh, base, glm::vec3(x + 0.55f, y + 0.18f, z + 0.55f), glm::vec3(0.72f, 0.62f, 1.1f), CColor{ 0.73f,0.91f,0.96f,1 }, false, -0.28f * i, -0.34f * s);
			}
			else {
				const float h = 4.1f + 0.48f * ((i + 1) % 3);
				TemaForma(sh, base, glm::vec3(x, y, z + h * 0.5f), glm::vec3(0.36f, 0.42f, h), CColor{ 0.29f,0.19f,0.10f,1 }, false, 0.18f * i, 0.035f * s);
				TemaForma(sh, base, glm::vec3(x - 0.68f, y, z + h), glm::vec3(2.8f, 2.2f, 1.65f), CColor{ 0.15f,0.40f,0.17f,1 }, true);
				TemaForma(sh, base, glm::vec3(x + 0.72f, y + 0.22f * s, z + h + 0.4f), glm::vec3(2.6f, 2.4f, 1.5f), CColor{ 0.24f,0.51f,0.22f,1 }, true);
				TemaForma(sh, base, glm::vec3(x, y - 0.55f * s, z + 0.42f), glm::vec3(1.65f, 1.15f, 0.92f), CColor{ 0.21f,0.46f,0.16f,1 }, true);
			}
		}
		// Objects at each end, kept away from the aiming camera's central axis.
		for (int i = -1; i <= 1; i += 2) {
			float x = s * 13.0f, y = i * 5.8f;
			if (gel) {
				TemaForma(sh, base, glm::vec3(x, y, z + 0.85f), glm::vec3(1.25f, 1.55f, 1.7f), CColor{ 0.60f,0.83f,0.94f,1 }, false, 0.42f * i, 0.18f * s);
				TemaForma(sh, base, glm::vec3(x - 0.42f * s, y + 0.55f * i, z + 0.4f), glm::vec3(0.8f, 0.75f, 0.8f), CColor{ 0.80f,0.93f,0.97f,1 }, false, -0.20f * i, 0.28f * s);
			}
			else {
				TemaForma(sh, base, glm::vec3(x, y, z + 1.8f), glm::vec3(0.42f, 0.46f, 3.6f), CColor{ 0.30f,0.21f,0.11f,1 }, false, 0, 0.07f * s);
				TemaForma(sh, base, glm::vec3(x, y, z + 3.8f), glm::vec3(3.2f, 2.8f, 1.8f), CColor{ 0.16f,0.42f,0.18f,1 }, true);
				TemaForma(sh, base, glm::vec3(x - 0.72f * s, y, z + 0.45f), glm::vec3(1.7f, 1.3f, 0.9f), CColor{ 0.26f,0.52f,0.19f,1 }, true);
			}
		}
	}
}

static void DibuixaClubClassicV2(GLuint sh, const glm::mat4& base)
{
	// VGI_ORBITAL_ARENA_V1: decorat independent de la taula i de la fisica.
	static GLuint cartell = 0, cosmos = 0;
	if (!cartell) cartell = UAB_CarregaTextura("textures/vgi_orbital_sign.png");
	if (!cosmos) cosmos = UAB_CarregaTextura("textures/vgi_orbital_panorama.jpg");
	auto cub = [&](float x, float y, float z, float a, float b, float c, float r, float g, float bl, bool llum = false) {
		UAB_Cub(sh, base, glm::vec3(x, y, z), glm::vec3(a, b, c), r, g, bl, llum);
		};
	// Plataforma de competicio i paviment modular amb geometria real.
	cub(0, 0, -2.80f, 30, 23, 0.50f, 0.16f, 0.20f, 0.29f);
	cub(0, 0, -2.49f, 14.6f, 8.4f, 0.10f, 0.24f, 0.30f, 0.39f);
	for (int s = -1; s <= 1; s += 2) {
		cub(0, s * 4.25f, -2.42f, 14.8f, 0.07f, 0.045f, 0.18f, 0.82f, 1.0f, true);
		cub(s * 7.4f, 0, -2.42f, 0.07f, 8.5f, 0.045f, 0.52f, 0.40f, 1.0f, true);
	}
	for (int i = -7; i <= 7; ++i) cub(i * 1.95f, 0, -2.54f, 0.025f, 22, 0.025f, 0.27f, 0.34f, 0.44f);
	for (int i = -5; i <= 5; ++i) cub(0, i * 2.0f, -2.53f, 29, 0.025f, 0.025f, 0.27f, 0.34f, 0.44f);
	// Observatori orbital: finestres panoramiques, consoles i pilars.
	for (int k = -1; k <= 1; k += 2) {
		const float s = static_cast<float>(k);
		cub(0, s * 11.0f, 4.6f, 29.8f, 0.5f, 14.0f, 0.16f, 0.20f, 0.30f);
		cub(s * 14.8f, 0, 4.6f, 0.5f, 22, 14.0f, 0.16f, 0.20f, 0.30f);
		// Cada cara es defineix des de l'esquerra de l'observador interior.
		UAB_Panell(sh, base, cosmos, glm::vec3(-s * 13.6f, s * 10.70f, -1.75f), glm::vec3(s * 27.2f, 0, 0), glm::vec3(0, 0, 8.6f));
		UAB_Panell(sh, base, cosmos, glm::vec3(s * 14.50f, s * 10.2f, -1.75f), glm::vec3(0, -s * 20.4f, 0), glm::vec3(0, 0, 8.6f));
		for (int i = -3; i <= 3; ++i) {
			cub(i * 4.2f, s * 10.45f, 2.7f, 0.32f, 0.65f, 10.4f, 0.30f, 0.37f, 0.48f);
			cub(i * 4.2f, s * 10.08f, 2.7f, 0.065f, 0.06f, 9.6f, 0.38f, 0.66f, 1.0f, true);
		}
		for (int i = -2; i <= 2; ++i) {
			cub(s * 14.27f, i * 4.1f, 2.7f, 0.65f, 0.32f, 10.4f, 0.30f, 0.37f, 0.48f);
			cub(s * 13.90f, i * 4.1f, 2.7f, 0.06f, 0.065f, 9.6f, 0.52f, 0.40f, 1.0f, true);
		}
		cub(0, s * 10.30f, -1.95f, 28.0f, 0.9f, 0.46f, 0.31f, 0.38f, 0.49f);
		cub(s * 14.1f, 0, -1.95f, 0.9f, 21.3f, 0.46f, 0.31f, 0.38f, 0.49f);
		cub(0, s * 10.0f, -1.68f, 28.0f, 0.06f, 0.065f, 0.18f, 0.82f, 1.0f, true);
		cub(s * 13.8f, 0, -1.68f, 0.06f, 21.3f, 0.065f, 0.52f, 0.40f, 1.0f, true);
		// Retol principal als dos extrems: mida 9 x 3.375, lluny del HUD.
		cub(s * 12.8f, 0, 0.70f, 0.32f, 9.4f, 3.75f, 0.045f, 0.08f, 0.14f);
		UAB_Panell(sh, base, cartell, glm::vec3(s * 12.60f, s * 4.5f, -0.9875f), glm::vec3(0, -s * 9.0f, 0), glm::vec3(0, 0, 3.375f));
		cub(s * 12.57f, 0, -1.12f, 0.055f, 9.25f, 0.07f, 0.30f, 0.84f, 1.0f, true);
		cub(s * 12.57f, 0, 2.52f, 0.055f, 9.25f, 0.07f, 0.52f, 0.40f, 1.0f, true);
		// Retol lateral, orientat correctament a cadascuna de les parets.
		cub(0, s * 9.6f, 0.60f, 8.7f, 0.28f, 3.5f, 0.045f, 0.08f, 0.14f);
		UAB_Panell(sh, base, cartell, glm::vec3(-s * 4.2f, s * 9.42f, -0.975f), glm::vec3(s * 8.4f, 0, 0), glm::vec3(0, 0, 3.15f));
		// Grades i bancs integrats als laterals, sense envair la taula.
		for (int i = -1; i <= 1; i += 2) {
			cub(i * 8.4f, s * 7.7f, -2.20f, 4.4f, 1.3f, 0.55f, 0.27f, 0.33f, 0.43f);
			cub(i * 8.4f, s * 8.2f, -1.67f, 4.4f, 0.35f, 0.85f, 0.19f, 0.24f, 0.36f);
			cub(i * 8.4f, s * 7.0f, -2.02f, 4.2f, 0.06f, 0.07f, 0.28f, 0.77f, 1.0f, true);
		}
		// Estructura superior oberta per no ocultar la camera zenital.
		cub(0, s * 9.8f, 7.6f, 29.0f, 0.9f, 0.40f, 0.27f, 0.34f, 0.47f);
		cub(0, s * 9.4f, 7.35f, 28.0f, 0.10f, 0.07f, 0.34f, 0.79f, 1.0f, true);
		cub(s * 13.8f, 0, 7.6f, 0.9f, 20.0f, 0.40f, 0.27f, 0.34f, 0.47f);
	}
}

static void DibuixaAulaUAB(GLuint sh, const glm::mat4& base)

{

	static GLuint paviment = 0, vidre = 0, pissarra = 0, placa = 0, fusta = 0, monitor = 0, sostre = 0;

	if (!paviment) paviment = UAB_CarregaTextura("textures/uab_v2_terra.jpg");

	if (!vidre) vidre = UAB_CarregaTextura("textures/uab_v2_vidriera.jpg");

	if (!pissarra) pissarra = UAB_CarregaTextura("textures/uab_aula_pissarra.png");

	if (!placa) placa = UAB_CarregaTextura("textures/uab_aula_placa.png");

	if (!fusta) fusta = UAB_CarregaTextura("textures/uab_v2_noguera.jpg");

	if (!monitor) monitor = UAB_CarregaTextura("textures/uab_v2_monitor.jpg");

	if (!sostre) sostre = UAB_CarregaTextura("textures/uab_v2_sostre.jpg");



	// Paviment realista fins a cada paret. Es veu sencer a la vista superior.

	UAB_Cub(sh, base, glm::vec3(0.0f, 0.0f, -2.82f),

		glm::vec3(49.0f, 38.0f, 0.60f), 0.28f, 0.33f, 0.35f);

	UAB_Panell(sh, base, paviment, glm::vec3(-24.0f, -18.5f, -2.515f),

		glm::vec3(48.0f, 0.0f, 0.0f), glm::vec3(0.0f, 37.0f, 0.0f));



	// Quatre murs 3D complets. El sostre (z=23) queda molt per sobre

	// de la camera superior del projecte (z=14), sense amagar les boles.

	for (int k = -1; k <= 1; k += 2)

	{

		const float s = static_cast<float>(k);

		UAB_Cub(sh, base, glm::vec3(0.0f, s * 18.20f, 10.0f),

			glm::vec3(48.0f, 0.35f, 25.0f), 0.35f, 0.40f, 0.42f);

		const glm::vec3 orig = s > 0 ? glm::vec3(-21.0f, 17.99f, -0.90f) : glm::vec3(21.0f, -17.99f, -0.90f);

		UAB_Panell(sh, base, vidre, orig,

			glm::vec3(s * 42.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 8.10f));

		// Estructura de vidre: muntants negres i travessers metal.lics.

		for (int j = -6; j <= 6; ++j)

			UAB_Cub(sh, base, glm::vec3(j * 3.27f, s * 17.91f, 2.95f),

				glm::vec3(0.10f, 0.12f, 8.45f), 0.13f, 0.20f, 0.23f);

		for (int j = 0; j < 3; ++j)

			UAB_Cub(sh, base, glm::vec3(0.0f, s * 17.90f, 0.05f + j * 3.10f),

				glm::vec3(42.0f, 0.12f, 0.12f), 0.13f, 0.20f, 0.23f);

		UAB_Cub(sh, base, glm::vec3(0.0f, s * 17.85f, 8.10f),

			glm::vec3(42.0f, 0.07f, 0.075f), 0.29f, 0.84f, 0.83f, true);

		// Franges d'absorcio acustica a la part alta, amb llum indirecta.

		for (int j = -3; j <= 3; ++j)

			UAB_Cub(sh, base, glm::vec3(j * 6.0f, s * 17.85f, 14.0f),

				glm::vec3(4.75f, 0.075f, 2.45f), 0.20f, 0.27f, 0.30f);

	}



	for (int k = -1; k <= 1; k += 2)

	{

		const float s = static_cast<float>(k);

		const float x = s > 0 ? 24.0f : -24.0f;

		UAB_Cub(sh, base, glm::vec3(x, 0.0f, 10.0f),

			glm::vec3(0.40f, 36.5f, 25.0f), 0.35f, 0.40f, 0.42f);

		const glm::vec3 orig = s > 0 ? glm::vec3(23.76f, 15.5f, -0.95f)

			: glm::vec3(-23.76f, -15.5f, -0.95f);

		UAB_Panell(sh, base, vidre, orig,

			glm::vec3(0.0f, s * -31.0f, 0.0f), glm::vec3(0.0f, 0.0f, 8.25f));

		for (int j = -4; j <= 4; ++j)

			UAB_Cub(sh, base, glm::vec3(x - s * 0.25f, j * 3.55f, 3.03f),

				glm::vec3(0.12f, 0.11f, 8.50f), 0.13f, 0.20f, 0.23f);

		UAB_Cub(sh, base, glm::vec3(x - s * 0.28f, 0.0f, 8.20f),

			glm::vec3(0.055f, 31.0f, 0.055f), 0.75f, 0.63f, 0.37f, true);

	}



	// Sostre alt: dona continuïtat al fons de qualsevol costat,

	// sense ocultar les boles a la vista superior (14 unitats d'altura).

	UAB_Cub(sh, base, glm::vec3(0.0f, 0.0f, 22.80f),

		glm::vec3(48.0f, 36.3f, 0.24f), 0.24f, 0.28f, 0.28f);

	UAB_Panell(sh, base, sostre, glm::vec3(-23.9f, -18.0f, 22.67f),

		glm::vec3(47.8f, 0.0f, 0.0f), glm::vec3(0.0f, 36.0f, 0.0f));

	for (int i = -3; i <= 3; ++i)

	{

		UAB_Cub(sh, base, glm::vec3(i * 6.0f, 0.0f, 22.53f),

			glm::vec3(0.13f, 33.0f, 0.10f), 0.21f, 0.27f, 0.30f);

		UAB_Cub(sh, base, glm::vec3(i * 6.0f, 0.0f, 22.45f),

			glm::vec3(0.045f, 31.0f, 0.045f), 0.95f, 0.77f, 0.49f, true);

	}



	// Pissarra digital UAB-VGI en un marc real, davant del mur del fons.

	UAB_Cub(sh, base, glm::vec3(14.15f, 0.0f, 1.73f),

		glm::vec3(0.21f, 12.0f, 6.10f), 0.13f, 0.19f, 0.23f);

	UAB_Cub(sh, base, glm::vec3(14.01f, 0.0f, 1.73f),

		glm::vec3(0.10f, 11.64f, 5.75f), 0.02f, 0.07f, 0.09f);

	// El panell te l'orientacio correcta cap a la camera de tir (-X).

	// L'UV V es capgira a UAB_Panell per corregir les lletres invertides.

	UAB_Panell(sh, base, pissarra, glm::vec3(13.951f, 5.65f, -1.10f),

		glm::vec3(0.0f, -11.30f, 0.0f), glm::vec3(0.0f, 0.0f, 5.66f));

	UAB_Cub(sh, base, glm::vec3(13.89f, 5.87f, 1.73f),

		glm::vec3(0.08f, 0.065f, 6.25f), 0.30f, 0.85f, 0.77f, true);

	UAB_Cub(sh, base, glm::vec3(13.89f, -5.87f, 1.73f),

		glm::vec3(0.08f, 0.065f, 6.25f), 0.30f, 0.85f, 0.77f, true);



	// Quatre estacions laterals detallades; no envaeixen les bandes.

	for (int costat = -1; costat <= 1; costat += 2)

	{

		const float s = static_cast<float>(costat);

		UAB_Estacio(sh, base, monitor, fusta, -5.5f, s * 9.20f, s);

		UAB_Estacio(sh, base, monitor, fusta, 5.5f, s * 9.20f, s);

		UAB_Planta(sh, base, 11.6f, s * 13.50f);

		UAB_Cub(sh, base, glm::vec3(0.0f, s * 6.75f, -2.44f),

			glm::vec3(23.0f, 0.055f, 0.04f), 0.92f, 0.71f, 0.40f, true);

	}

	// Placa UAB sobre el terra, visible quan la camera es superior.

	UAB_Panell(sh, base, placa, glm::vec3(-12.0f, -7.4f, -2.495f),

		glm::vec3(5.70f, 0.0f, 0.0f), glm::vec3(0.0f, 2.10f, 0.0f));



	// L'estat OpenGL del decorat no pot canviar els colors Blender.

	glBindTexture(GL_TEXTURE_2D, 0);

	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);

	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);

	glUniform1i(glGetUniformLocation(sh, "flag_invert_y"), GL_FALSE);

	CColor blancModel = { 1.0f,1.0f,1.0f,1.0f };

	bool materialModel[5] = { false,true,true,true,true };

	SeleccionaColorMaterial(sh, blancModel, materialModel);

}

void dibuixa_EscenaGL(GLuint sh_programID, bool eix, GLuint axis_Id, CMask3D reixa, CPunt3D hreixa, char objecte,
	CColor col_object, bool sw_mat[5],
	bool textur, GLuint texturID[NUM_MAX_TEXTURES], bool textur_map, bool flagInvertY,
	int nptsU, CPunt3D PC_u[MAX_PATCH_CORBA], GLfloat pasCS, bool sw_PC, bool dib_TFrenet,
	COBJModel* objecteOBJ,
	glm::mat4 MatriuTG, GLuint texturesBoles[16],
	float posicioBolaBlancaX, float posicioBolaBlancaY, glm::mat4 rotacioBolaBlanca,
	bool bolaBlancaActiva, const glm::vec2 posicioBolesColor[15],
	const glm::mat4 rotacioBolesColor[15], const bool bolesColorActives[15], float angleTac, float desplacamentTac, bool mostrarTac, const float enfonsamentTronera[16], bool mostrarLiniaBlanca, COBJModel* taulaOBJ, bool modeEscacs, const FutbolBillar* futbol, bool mostrarTacFutbol,
	const PrediccioTirBillar* prediccioTir, ControladorSkinBlanca* skinBlanca, bool maEscacs, int tornEscacs, bool superiorEscacs, COBJModel* tacOBJ)
{
	float altfar = 0;
	GLint npunts = 0, nvertexs = 0;
	int i, j, k;
	GLdouble tras[3]; //Sierpinski Sponge
	CColor color_vermell, color_Mar;
	bool sw_material[5];

	// Matrius de Transformaci?
	glm::mat4 ModelMatrix(1.0), TransMatrix(1.0); // ScaleMatrix(1.0), RotMatrix(1.0);
	//glm::mat4 NormalMatrix(1.0);

// VAO
	CVAO objectVAO;
	objectVAO.vaoId = 0;	objectVAO.vboId = 0;	objectVAO.nVertexs = 0;

	tras[0] = 0.0;	tras[1] = 0.0; tras[2] = 0.0;
	color_vermell.r = 1.0;	color_vermell.g = 0.0; color_vermell.b = 0.0; color_vermell.a = 1.0;
	sw_material[0] = false;	sw_material[1] = true; sw_material[2] = true; sw_material[3] = false;	sw_material[4] = true;

	// Shader Visualitzaci? Objectes
	glUseProgram(sh_programID);

	// Parametritzaci? i activaci?/desactivaci? de textures
	if (texturID[0] != 0) SetTextureParameters(0, texturID[0], true, true, textur_map, false);
	if (textur) {
		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_TRUE); //glEnable(GL_TEXTURE_2D);
		glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_TRUE); //glEnable(GL_MODULATE);
	}
	else {
		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE); //glDisable(GL_TEXTURE_2D);
		glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_FALSE); //glDisable(GL_MODULATE);
	}
	glUniform1i(glGetUniformLocation(sh_programID, "flag_invert_y"), flagInvertY);

	// Attribute Locations must be setup before calling glLinkProgram()
	glBindAttribLocation(sh_programID, 0, "in_Vertex");		// V?rtexs
	glBindAttribLocation(sh_programID, 1, "in_Color");		// Color
	glBindAttribLocation(sh_programID, 2, "in_Normal");		// Normals
	glBindAttribLocation(sh_programID, 3, "in_TexCoord");	// Textura

	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	SeleccionaColorMaterial(sh_programID, col_object, sw_mat);

	switch (objecte)
	{

		// Arc
	case ARC:
		// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color de l'objecte.
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		arc(sh_programID, MatriuTG, sw_mat);

		// Activar transpar?ncia
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		// Dibuix geometria Mar
		color_Mar.r = 0.5;	color_Mar.g = 0.4; color_Mar.b = 0.9; color_Mar.a = 0.5;
		// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color de l'objecte.
		SeleccionaColorMaterial(sh_programID, color_Mar, sw_mat);
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);

		draw_TriVAO_Object(MAR_FRACTAL_VAO);

		// Desactivar transpar?ncia
		glDisable(GL_BLEND);
		break;

		// Dibuix de l'objecte TIE (Nau enemiga Star Wars)
	case TIE:
		tie(sh_programID, MatriuTG, sw_mat);
		break;

		// Dibuix de l'objecte OBJ
	case OBJOBJ:
		ModelMatrix = MatriuTG;
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);

		// Definir caracter?stiques material de cada punt
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		// Objecte OBJ: Dibuix de l'objecte OBJ amb textures amb varis VAO's, un per a cada material.
		objecteOBJ->draw_TriVAO_OBJ(sh_programID);	// Dibuixar VAO a pantalla
		break;

		// Corba Bezier
	case C_BEZIER:
		// Dibuixar Punts de Control
		if (sw_PC)
		{	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color vermell.
			SeleccionaColorMaterial(sh_programID, color_vermell, sw_material);

			for (int i = 0; i < nptsU; i++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(PC_u[i].x, PC_u[i].y, PC_u[i].z));
				// Pas ModelViewMatrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLU_SPHERE);	//draw_TriVAO_Object(GLU_SPHERE); //gluSphere(5.0, 20, 20);
			}

		}
		// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color de l'objecte.
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		ModelMatrix = MatriuTG;
		// Pas ModelViewMatrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_LinEBO_Object(CRV_BEZIER); //draw_LinVAO_Object(CRV_BEZIER); //draw_Bezier_Curve(nptsU, PC_u, pasCS, false);
		if (dib_TFrenet) draw_TFBezier_Curve(sh_programID, PC_u, nptsU, pasCS, false); // Dibuixar Triedre de Frenet
		break;

		// Corba Lemniscata
	case C_LEMNISCATA:
		// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color de l'objecte.
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		ModelMatrix = MatriuTG;
		// Pas ModelViewMatrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_LinEBO_Object(CRV_LEMNISCATA3D);  //draw_LinVAO_Object(CRV_LEMNISCATA3D); //draw_Lemniscata3D(800, pasCS*20.0);
		if (dib_TFrenet) draw_TFLemniscata3D(sh_programID, 800, pasCS * 20.0);
		break;

		// Corba BSpline
	case C_BSPLINE:
		// Dibuixar Punts de Control
		if (sw_PC)
		{	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color vermell.
			SeleccionaColorMaterial(sh_programID, color_vermell, sw_material);
			for (int i = 0; i < nptsU; i++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(PC_u[i].x, PC_u[i].y, PC_u[i].z));
				// Pas ModelViewMatrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLU_SPHERE); //draw_TriVAO_Object(GLU_SPHERE); //gluSphere(5.0, 20, 20);
			}
		}
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		ModelMatrix = MatriuTG;
		// Pas ModelViewMatrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_LinEBO_Object(CRV_BSPLINE); //draw_LinVAO_Object(CRV_BSPLINE); //draw_BSpline_Curve(nptsU, PC_u, pasCS);
		if (dib_TFrenet) draw_TFBSpline_Curve(sh_programID, PC_u, nptsU, pasCS); // Dibuixar Triedre de Frenet
		break;

		// Corba Hermitte
	case C_HERMITTE:
		// Dibuixar Punts de Control
		if (sw_PC)
		{	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color vermell.
			SeleccionaColorMaterial(sh_programID, color_vermell, sw_material);
			for (int i = 0; i < nptsU; i++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(PC_u[i].x, PC_u[i].y, PC_u[i].z));
				// Pas ModelViewMatrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLU_SPHERE); //draw_TriVAO_Object(GLU_SPHERE); //gluSphere(5.0, 20, 20);
			}
		}
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		ModelMatrix = MatriuTG;
		// Pas ModelViewMatrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_LinEBO_Object(CRV_HERMITTE);	//draw_LinVAO_Object(CRV_HERMITTE);
		if (dib_TFrenet) draw_TFHermitte_Curve(sh_programID, PC_u, nptsU, pasCS); // Dibuixar Triedre de Frenet
		break;

		// Corba Catmull-Rom
	case C_CATMULL_ROM:
		// Dibuixar Punts de Control
		if (sw_PC)
		{	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material pel color vermell.
			SeleccionaColorMaterial(sh_programID, color_vermell, sw_material);
			for (int i = 0; i < nptsU; i++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(PC_u[i].x, PC_u[i].y, PC_u[i].z));
				// Pas ModelViewMatrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				// Pas NormalMatrix a shader
				//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
				//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
				draw_TriEBO_Object(GLU_SPHERE); //gluSphere(5.0, 20, 20);
			}
		}
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		ModelMatrix = MatriuTG;
		// Pas ModelViewMatrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		// Pas NormalMatrix a shader
		//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
		//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
		//draw_LinVAO_Object(CRV_CATMULL_ROM);
		draw_LinEBO_Object(CRV_CATMULL_ROM);
		if (dib_TFrenet) draw_TFCatmullRom_Curve(sh_programID, PC_u, nptsU, pasCS); // Dibuixar Triedre de Frenet
		break;

		// Matriu de Primitives SENSE pre-compilaci? pr?via en VBO (precompilaci?, draw i alliberaci? VBO en una funci?)
	case MATRIUP:
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		for (i = 0; i < 10; i++)
			for (j = 0; j < 10; j++)
				for (k = 0; k < 10; k++)
				{
					TransMatrix = glm::translate(MatriuTG, vec3(i * 15.0f, j * 15.0f, k * 15.0));
					ModelMatrix = glm::scale(TransMatrix, vec3(5.0f, 5.0f, 5.0f));
					// Pas ModelView Matrix a shader
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					// Pas NormalMatrix a shader
					//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
					//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
					glutSolidCube(1.0);
					//glutSolidTorus(1.0,2.0,20,20);
					//glutSolidOctahedron();
					//glutSolidTetrahedron();
					//glutSolidIcosahedron();
					//glutSolidRhombicDodecahedron();
					//glutSolidSierpinskiSponge(3,tras,1.0);
					//glutSolidTeapot(1.0);
					//gluCylinder(0.5,0.5,1.0,20,20);
					//gluSphere(1.0, 20, 20);
				}
		for (i = 0; i < 10; i++)
			for (j = 0; j < 10; j++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(i * 15.0f, j * 15.0f, 160.0f));
				// Pas ModelView Matrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				// Pas NormalMatrix a shader
				//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
				//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
				  //glScaled(5.0, 5.0, 5.0);
				  //glutSolidCube(1.0);
				glutSolidTorus(2.0, 3.0, 20, 20);
				//glutSolidOctahedron();
				//glutSolidTetrahedron();
				//glutSolidIcosahedron();
				//glutSolidRhombicDodecahedron();
				//glutSolidSierpinskiSponge(3,tras,1.0);
				//glutSolidTeapot(1.0);
				//gluCylinder(0.5,0.5,1.0,20,20);
				//gluSphere(1.0, 20, 20);
			}
		// Dibuix una esfera
		TransMatrix = glm::translate(MatriuTG, vec3(200.0f, 200.0f, 200.0f));
		ModelMatrix = glm::scale(TransMatrix, vec3(5.0f, 5.0f, 5.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		// Pas NormalMatrix a shader
		//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
		//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
		gluSphere(1.0, 20, 20);
		break;

		// Matriu de Primitives AMB pre-compilaci? pr?via en VBO 
		//	(separaci? en 3 funcions: *_VBO() per precompilaci?, draw*() per dibuix i deleteVBO() per alliberar VBO)
	case MATRIUP_VAO:
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);

		for (i = 0; i < 10; i++)
			for (j = 0; j < 10; j++)
				for (k = 0; k < 10; k++)
				{
					TransMatrix = glm::translate(MatriuTG, vec3(i * 15.0f, j * 15.0f, k * 15.0f));
					ModelMatrix = glm::scale(TransMatrix, vec3(5.0f, 5.0f, 5.0f));
					// Pas ModelView Matrix a shader
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					// Pas NormalMatrix a shader
					//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
					//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
					draw_TriEBO_Object(GLUT_CUBE); //drawSolidCube();	// Dibuix del cub dins VBO.

				}

		for (i = 0; i < 10; i++)
			for (j = 0; j < 10; j++)
			{
				ModelMatrix = glm::translate(MatriuTG, vec3(i * 15.0f, j * 15.0f, 160.0f));
				// Pas ModelView Matrix a shader
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				// Pas NormalMatrix a shader
				//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
				//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
				draw_TriEBO_Object(GLUT_TORUS); //drawSolidTorus(nvertexs);
			}

		// Dibuix una esfera
		TransMatrix = glm::translate(MatriuTG, vec3(200.0f, 200.0f, 200.0f));
		ModelMatrix = glm::scale(TransMatrix, vec3(5.0f, 5.0f, 5.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		// Pas NormalMatrix a shader
		//NormalMatrix = transpose(inverse(MatriuVista * ModelMatrix));
		//glUniformMatrix4fv(glGetUniformLocation(sh_programID, "normalMatrix"), 1, GL_FALSE, &NormalMatrix[0][0]);
		draw_TriEBO_Object(GLU_SPHERE); //gluSphere(1.0, 20, 20);
		break;

		// Dibuix de la resta d'objectes
	default:
		SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
		dibuixa(sh_programID, objecte, MatriuTG, texturesBoles,
			posicioBolaBlancaX, posicioBolaBlancaY, rotacioBolaBlanca,
			bolaBlancaActiva, posicioBolesColor, rotacioBolesColor, bolesColorActives,
			angleTac, desplacamentTac, mostrarTac, enfonsamentTronera, mostrarLiniaBlanca, taulaOBJ, modeEscacs, futbol, mostrarTacFutbol, prediccioTir, skinBlanca, maEscacs, tornEscacs, superiorEscacs, tacOBJ);
		break;
	}

	// Enviar les comandes gr?fiques a pantalla
	//	glFlush();
}


// dibuixa: Funci? que dibuixa objectes simples de la llibreria GLUT segons obj
// VGI_TAC_COMU: mateix tac al classic i al futbol, amb separacio segons el radi.
// VGI_MA_ESCACS_V52: ma de marbre/ivori, model procedural articulat.
// La punta del dit toca la blanca quan la reculada arriba a zero.
static void DibuixaMaEscacs(GLuint sh, const glm::mat4& baseTac, float reculada)
{
	const glm::mat4 base = glm::translate(baseTac, glm::vec3(-reculada, 0.0f, 0.0f));
	const CColor ivori = { 0.94f,0.89f,0.77f,1.0f };
	const CColor ombra = { 0.83f,0.77f,0.64f,1.0f };
	const CColor ungla = { 0.99f,0.96f,0.89f,1.0f };
	const CColor metall = { 0.72f,0.47f,0.16f,1.0f };
	const CColor puny = { 0.13f,0.16f,0.23f,1.0f };
	auto oval = [&](float x, float y, float z, float a, float b, float c, CColor color, float rz = 0.0f, float ry = 0.0f) {
		TemaForma(sh, base, glm::vec3(x, y, z), glm::vec3(a, b, c), color, true, rz, ry);
		};
	// Punys, canell, palmell i dors: volum continu, sense ungles exagerades.
	oval(-0.74f, 0.075f, 0.13f, 0.25f, 0.22f, 0.19f, puny);
	oval(-0.63f, 0.075f, 0.13f, 0.075f, 0.225f, 0.195f, metall);
	oval(-0.57f, 0.075f, 0.12f, 0.18f, 0.145f, 0.135f, ivori);
	oval(-0.43f, 0.075f, 0.095f, 0.30f, 0.235f, 0.155f, ivori, 0.0f, 0.13f);
	// Index: tres falanges, amb la punta a x=-0.11 (radi fisic de la blanca).
	oval(-0.302f, -0.009f, 0.064f, 0.164f, 0.074f, 0.078f, ivori, 0.0f, 0.27f);
	oval(-0.220f, -0.009f, 0.038f, 0.112f, 0.065f, 0.068f, ivori, 0.0f, 0.18f);
	oval(-0.155f, -0.009f, 0.025f, 0.090f, 0.057f, 0.061f, ivori);
	oval(-0.148f, -0.009f, 0.052f, 0.050f, 0.039f, 0.012f, ungla);
	// La resta de dits es pleguen sota el palmell; cada dit te tres volums.
	for (int k = 0; k < 3; ++k) {
		const float y = 0.060f + k * 0.058f;
		const float x = -0.32f - k * 0.028f;
		const float mida = 1.0f - k * 0.09f;
		oval(x, y, 0.072f, 0.126f * mida, 0.061f, 0.070f, ivori, 0.10f, 0.65f);
		oval(x + 0.028f * mida, y, 0.022f, 0.070f, 0.059f, 0.069f, ivori, 0.0f, 1.20f);
		oval(x - 0.007f, y, -0.015f, 0.084f * mida, 0.055f, 0.054f, ombra, 0.0f, -0.30f);
	}
	// Polze al costat contrari, diagonal i lleugerament flexionat.
	oval(-0.445f, -0.055f, 0.060f, 0.145f, 0.087f, 0.085f, ivori, -0.70f, 0.25f);
	oval(-0.375f, -0.106f, 0.030f, 0.112f, 0.071f, 0.072f, ivori, 0.15f, 0.25f);
	oval(-0.343f, -0.095f, 0.032f, 0.065f, 0.061f, 0.064f, ivori);
}

static void DibuixaTacComu(GLuint sh_programID, const glm::mat4& baseTac, float desplacamentTac, float extra, float altura, COBJModel* tacOBJ = nullptr)
{
	// Model del Marti; si no s'ha pogut carregar, conservem el tac procedural.
	if (tacOBJ != nullptr)
	{
		glUniform1i(glGetUniformLocation(sh_programID, "sw_material"), 1);
		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
		glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 0);
		glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_FALSE);
		// VGI_TAC_ALTURA_V2: punta a l'altura del centre de la bola i cul lleugerament elevat.
		// El model te la punta a x=+0.65, z=+0.211 aproximadament.
		const float inclinacioTac = radians(8.0f);
		const float escalaTac = 1.8f;
		const float xPunta = 0.65f * cos(inclinacioTac) + 0.211f * sin(inclinacioTac);
		const float zPunta = -0.65f * sin(inclinacioTac) + 0.211f * cos(inclinacioTac);
		// La punta queda a la vora de la bola (radi aproximat 0.11) i a l'altura del seu centre.
		glm::mat4 m = glm::translate(baseTac,
			vec3(-0.11f - escalaTac * xPunta - desplacamentTac - extra,
				0.0f, -escalaTac * zPunta));
		m = glm::rotate(m, inclinacioTac, vec3(0.0f, 1.0f, 0.0f));
		m = glm::scale(m, vec3(escalaTac));
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &m[0][0]);
		tacOBJ->draw_TriVAO_OBJ(sh_programID);
		glUniform1i(glGetUniformLocation(sh_programID, "sw_material"), 0);
		return;
	}
	CColor blancPunta = { 0.88f, 0.91f, 0.86f, 1.0f };
	CColor gomaTac = { 0.07f, 0.08f, 0.09f, 1.0f };
	bool materialTac[5] = { false, true, true, true, true };
	// Eix local Z del cilindre convertit a -X del tac.
	auto segment = [&](float inici, float llarg, float radi, CColor c) {
		SeleccionaColorMaterial(sh_programID, c, materialTac);
		glm::mat4 m = glm::translate(baseTac, vec3(-inici - desplacamentTac - extra, 0.0f, altura));
		m = glm::rotate(m, radians(-90.0f), vec3(0, 1, 0));
		m = glm::scale(m, vec3(radi, radi, llarg));
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &m[0][0]);
		draw_TriEBO_Object(GLUT_CYLINDER);
		};
	CColor guix = { 0.90f,0.89f,0.86f,1.0f }; // Punta neutra: evita que el tac adopti el blau del guix.
	CColor aur = { 0.72f,0.49f,0.20f,1.0f };
	CColor noguera = { 0.43f,0.20f,0.075f,1.0f };
	CColor maple = { 0.82f,0.64f,0.39f,1.0f };
	segment(0.15f, 0.035f, 0.022f, guix);
	segment(0.185f, 0.065f, 0.023f, blancPunta);
	for (int k = 0; k < 10; ++k)
		segment(0.25f + k * 0.115f, 0.115f, 0.024f + k * 0.0012f, maple);
	segment(1.40f, 0.045f, 0.039f, aur);
	segment(1.445f, 0.28f, 0.040f, noguera);
	segment(1.725f, 0.38f, 0.045f, gomaTac);
	for (int k = 0; k < 8; ++k) segment(1.74f + k * 0.045f, 0.009f, 0.046f, noguera);
	segment(2.105f, 0.045f, 0.047f, aur);
	segment(2.15f, 0.07f, 0.046f, noguera);
}

// VGI_FUTBOL_JUGADORS_V4: figures procedurals sobre una base de radi 0.16.
static void DibuixaJugadorFutbol(GLuint sh, const glm::mat4& base, const FutbolBillar& f, int i)
{
	const bool blau = i <= 5;
	const int dorsal = blau ? i : i - 5;
	const auto p = f.p[i];
	const auto v = f.v[i];
	float yaw = blau ? 0.0f : 3.14159265f;
	if (v.x * v.x + v.y * v.y > 0.0025f) yaw = std::atan2(v.y, v.x);
	else if (!f.moviment && f.seleccio == i) yaw = f.angle;
	const glm::mat4 b = glm::rotate(glm::translate(base, glm::vec3(p.x, p.y, 0.140f)), yaw, glm::vec3(0, 0, 1));
	const auto& kit = EquipacionsFutbol::obte(f.equipacio[blau ? 0 : 1]);
	const CColor equip = { kit.principal[0],kit.principal[1],kit.principal[2],1 };
	const CColor fosc = { kit.pantalons[0],kit.pantalons[1],kit.pantalons[2],1 };
	const CColor accent = { kit.accent[0],kit.accent[1],kit.accent[2],1 };
	const CColor dorsalColor = (kit.principal[0] + kit.principal[1] + kit.principal[2] > 1.65f) ? CColor{ 0.04f,0.04f,0.06f,1 } : CColor{ 0.94f,0.95f,0.93f,1 };
	const CColor blanc = { 0.94f,0.95f,0.93f,1 };
	const CColor pell = dorsal % 2 ? CColor{ 0.70f,0.43f,0.25f,1 } : CColor{ 0.89f,0.67f,0.46f,1 };
	const CColor cabell = { 0.12f,0.075f,0.045f,1 };
	auto forma = [&](float x, float y, float z, float a, float d, float h, CColor c, bool esfera = false) {
		TemaForma(sh, b, glm::vec3(x, y, z), glm::vec3(a, d, h), c, esfera);
		};
	// VGI_FUTBOL_ESTETICA_06: base de suport assentada al camp i del color de l'equip.
	bool mat[5] = { false,true,true,true,true };
	auto capaBase = [&](float z, float radi, float alcada, CColor color) {
		SeleccionaColorMaterial(sh, color, mat);
		glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
		glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);
		glm::mat4 disc = glm::scale(glm::translate(b, glm::vec3(0, 0, z)), glm::vec3(radi, radi, alcada));
		glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &disc[0][0]);
		draw_TriEBO_Object(GLUT_CYLINDER);
		};
	const CColor baseFosca = { equip.r * 0.72f, equip.g * 0.72f, equip.b * 0.72f, 1.0f };
	capaBase(0.000f, FutbolBillar::radi * 1.10f, 0.014f, baseFosca);
	capaBase(0.014f, FutbolBillar::radi * 1.06f, 0.024f, equip);
	// La geometria del cilindre nomes dibuixa els laterals: tanquem la cara superior
	// amb un disc pla del mateix color i radi que la vora superior de la base.
	SeleccionaColorMaterial(sh, equip, mat);
	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);
	glm::mat4 tapaBase = glm::scale(
		glm::translate(b, glm::vec3(0.0f, 0.0f, 0.038f)),
		glm::vec3(FutbolBillar::radi * 1.06f));
	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &tapaBase[0][0]);
	draw_TriEBO_Object(GLU_DISK);
	// Botes, mitjons, pantalons, samarreta, bracos i cap.
	for (int s = -1; s <= 1; s += 2) {
		forma(0.026f, s * 0.040f, 0.058f, 0.105f, 0.060f, 0.042f, fosc, true);
		forma(0, s * 0.040f, 0.115f, 0.049f, 0.052f, 0.096f, blanc);
		forma(0, s * 0.041f, 0.185f, 0.078f, 0.068f, 0.100f, fosc);
		forma(0, s * 0.103f, 0.285f, 0.054f, 0.049f, 0.119f, equip, true);
		forma(0.013f, s * 0.112f, 0.224f, 0.048f, 0.041f, 0.077f, pell, true);
	}
	forma(0, 0, 0.275f, 0.128f, 0.174f, 0.153f, equip, true);
	if (kit.ratlles) {
		// Raised vertical bands on the front and back of the rounded shirt.
		for (int costat = -1; costat <= 1; costat += 2)
			for (int banda = -1; banda <= 1; banda += 2)
				forma(costat * 0.047f, banda * 0.037f, 0.275f, 0.035f, 0.026f, 0.122f, accent, true);
	}
	else {
		forma(0.0f, 0.0f, 0.333f, 0.075f, 0.092f, 0.018f, accent, true);
	}
	forma(0, 0, 0.224f, 0.133f, 0.154f, 0.028f, blanc);
	forma(0, 0, 0.348f, 0.065f, 0.065f, 0.040f, pell, true);
	forma(0, 0, 0.385f, 0.115f, 0.112f, 0.128f, pell, true);
	forma(-0.012f, 0, 0.427f, 0.116f, 0.112f, 0.058f, cabell, true);
	forma(0.054f, 0, 0.380f, 0.027f, 0.031f, 0.036f, pell, true);
	// Dorsals 1..5: set segments sobre l'esquena (X negatiu).
	static const unsigned char mascara[5] = { 6,91,79,102,109 };
	const unsigned char m = mascara[dorsal - 1];
	const float yy[7] = { 0,-0.020f,-0.020f,0,0.020f,0.020f,0 };
	const float zz[7] = { 0.310f,0.297f,0.271f,0.258f,0.271f,0.297f,0.284f };
	for (int k = 0; k < 7; ++k) if (m & (1 << k)) {
		const bool hor = k == 0 || k == 3 || k == 6;
		forma(-0.066f, yy[k], zz[k], 0.009f, hor ? 0.035f : 0.007f, hor ? 0.007f : 0.024f, dorsalColor);
	}
}

// VGI_FUTBOL_EFECTES_V5: preview cached by shot state, and goal confetti.
static void DibuixaPrediccioFutbol(GLuint sh, const glm::mat4& base, const FutbolBillar& f)
{
	static FutbolBillar anterior;
	static PrediccioFutbol pred;
	static bool valid = false;
	const float forca = f.carregant ? f.forca : 0.55f;
	bool canvi = !valid || f.seleccio != anterior.seleccio || f.angle != anterior.angle ||
		f.carregant != anterior.carregant ||
		forca != (anterior.carregant ? anterior.forca : 0.55f);
	for (int i = 0;i < 11;++i) if (f.p[i].x != anterior.p[i].x || f.p[i].y != anterior.p[i].y) canvi = true;
	if (canvi) { pred = prediuFutbol(f); anterior = f; valid = true; }
	// Interpolate samples into evenly spaced short dashes. Gold=player, cyan=ball.
	for (int tipus = 0;tipus < 2;++tipus) {
		const auto* punts = tipus == 0 ? pred.fitxa : pred.pilota;
		const int nPunts = tipus == 0 ? pred.nFitxa : pred.nPilota;
		const CColor color = tipus == 0 ? CColor{ 1,0.78f,0.18f,1 } : CColor{ 0.25f,0.95f,1,1 };
		float acumulat = 0.0f;
		for (int k = 1;k < nPunts;++k) {
			const float dx = punts[k].x - punts[k - 1].x, dy = punts[k].y - punts[k - 1].y;
			const float d = std::sqrt(dx * dx + dy * dy);
			if (d < 0.0001f) continue;
			while (acumulat < d) {
				const float t = acumulat / d;
				const float x = punts[k - 1].x + dx * t;
				const float y = punts[k - 1].y + dy * t;
				if (std::abs(x) < FutbolBillar::limitX && std::abs(y) < FutbolBillar::limitY)
					UAB_Cub(sh, base, glm::vec3(x, y, 0.165f), glm::vec3(0.055f, 0.055f, 0.012f), color.r, color.g, color.b, true);
				acumulat += 0.19f;
			}
			acumulat -= d;
		}
		// Keep the visual endpoint exact, even when the last dash is shorter
		// than the regular spacing between preview dots.
		if (nPunts > 1) {
			const auto& final = punts[nPunts - 1];
			if (std::abs(final.x) < FutbolBillar::limitX &&
				std::abs(final.y) < FutbolBillar::limitY)
				UAB_Cub(sh, base, glm::vec3(final.x, final.y, 0.165f),
					glm::vec3(0.055f, 0.055f, 0.012f), color.r, color.g, color.b, true);
		}
	}
}
static void DibuixaCelebracioFutbol(GLuint sh, const glm::mat4& base, const FutbolBillar& f)
{
	if (f.esperaGol <= 0 || f.ultimGol == 0) return;
	const float t = (std::max)(0.0f, 3.2f - f.esperaGol);
	const float costat = f.ultimGol == 1 ? 1.0f : -1.0f;
	const auto& kit = EquipacionsFutbol::obte(f.equipacio[f.ultimGol == 1 ? 0 : 1]);
	const CColor equip = { kit.principal[0],kit.principal[1],kit.principal[2],1 };
	// Deterministic ballistic confetti, no changes to simulation or random state.
	for (int k = 0; k < 48; ++k) {
		const float retard = 0.025f * (k % 9), u = t - retard;
		if (u < 0) continue;
		const float a = k * 2.39996323f;
		const float v = 0.65f + 0.12f * (k % 8);
		const float z = 0.25f + (2.6f + 0.14f * (k % 7)) * u - 2.2f * u * u;
		if (z < 0.16f) continue;
		const CColor c = k % 3 == 0 ? CColor{ 1,0.78f,0.18f,1 } : k % 3 == 1 ? equip : CColor{ 0.95f,0.95f,1,1 };
		TemaForma(sh, base, glm::vec3(costat * 4.55f + std::cos(a) * v * u, std::sin(a) * v * u, z),
			glm::vec3(0.065f, 0.035f, 0.10f), c, false, a + u * 5.0f, u * 7.0f);
	}
	// Pulsing luminous frame on the scoring goal.
	const float llum = 0.65f + 0.35f * std::sin(t * 16.0f);
	const float x = costat * 4.84f;
	UAB_Cub(sh, base, glm::vec3(x, 0, 1.09f), glm::vec3(0.10f, 1.82f, 0.065f), equip.r * llum, equip.g * llum, equip.b * llum, true);
	for (int s = -1; s <= 1; s += 2) UAB_Cub(sh, base, glm::vec3(x, s * 0.85f, 0.60f), glm::vec3(0.11f, 0.11f, 0.90f), equip.r * llum, equip.g * llum, equip.b * llum, true);
}


// Pilota de futbol clàssica: 12 pentàgons negres i 20 hexàgons blancs.
// La malla és un icosaedre truncat; tots els vèrtexs es projecten sobre
// una esfera perquè els panells segueixin la curvatura de la pilota.
static void DibuixaPilotaFutbol(GLuint sh, const glm::mat4& base,
	const FutbolBillar& f)
{
	struct Vertex { GLfloat v[12]; };
	static GLuint vao = 0, vbo = 0;
	static GLsizei vertexCount = 0;
	static GLsizei vertexCountNegres = 0;

	if (!vao) {
		const float t = (1.0f + std::sqrt(5.0f)) * 0.5f;
		std::vector<glm::vec3> ico = {
			{ -1,t,0 },{ 1,t,0 },{ -1,-t,0 },{ 1,-t,0 },
			{ 0,-1,t },{ 0,1,t },{ 0,-1,-t },{ 0,1,-t },
			{ t,0,-1 },{ t,0,1 },{ -t,0,-1 },{ -t,0,1 }
		};
		for (auto& p : ico) p = glm::normalize(p);

		const int faces[20][3] = {
			{ 0,11,5 },{ 0,5,1 },{ 0,1,7 },{ 0,7,10 },{ 0,10,11 },
			{ 1,5,9 },{ 5,11,4 },{ 11,10,2 },{ 10,7,6 },{ 7,1,8 },
			{ 3,9,4 },{ 3,4,2 },{ 3,2,6 },{ 3,6,8 },{ 3,8,9 },
			{ 4,9,5 },{ 2,4,11 },{ 6,2,10 },{ 8,6,7 },{ 9,8,1 }
		};

		std::vector<std::vector<int>> veins(ico.size());
		for (const auto& face : faces) {
			for (int e = 0; e < 3; ++e) {
				const int a = face[e], b = face[(e + 1) % 3];
				if (std::find(veins[a].begin(), veins[a].end(), b) == veins[a].end())
					veins[a].push_back(b);
				if (std::find(veins[b].begin(), veins[b].end(), a) == veins[b].end())
					veins[b].push_back(a);
			}
		}

		std::vector<Vertex> data;
		auto puntTruncat = [&](int a, int b) {
			return glm::normalize((2.0f * ico[a] + ico[b]) / 3.0f);
			};
		auto afegeixCara = [&](std::vector<glm::vec3> poly, bool negre) {
			glm::vec3 centre(0);
			for (const auto& p : poly) centre += p;
			centre = glm::normalize(centre);
			glm::vec3 n = glm::cross(poly[1] - poly[0], poly[2] - poly[0]);
			if (glm::dot(n, centre) < 0.0f) std::reverse(poly.begin(), poly.end());

			(void)negre; // El color es fixa per lot amb SeleccionaColorMaterial().
			for (size_t k = 1; k + 1 < poly.size(); ++k) {
				const glm::vec3 tri[3] = { poly[0], poly[k], poly[k + 1] };
				for (const auto& p : tri) {
					const glm::vec3 normal = glm::normalize(p);
					Vertex out{};
					out.v[0] = p.x; out.v[1] = p.y; out.v[2] = p.z;
					out.v[3] = 1.0f; out.v[4] = 1.0f; out.v[5] = 1.0f; out.v[6] = 1.0f;
					out.v[7] = normal.x; out.v[8] = normal.y; out.v[9] = normal.z;
					out.v[10] = 0.0f; out.v[11] = 0.0f;
					data.push_back(out);
				}
			}
			};

		// Els 12 pentàgons negres, ordenats al voltant de cada vèrtex original.
		for (int i = 0; i < static_cast<int>(ico.size()); ++i) {
			const glm::vec3 normal = ico[i];
			glm::vec3 tangent = glm::normalize(glm::cross(
				std::fabs(normal.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0), normal));
			const glm::vec3 bitangent = glm::cross(normal, tangent);
			auto veinsI = veins[i];
			std::sort(veinsI.begin(), veinsI.end(), [&](int a, int b) {
				const glm::vec3 pa = puntTruncat(i, a);
				const glm::vec3 pb = puntTruncat(i, b);
				const float aa = std::atan2(glm::dot(pa, bitangent), glm::dot(pa, tangent));
				const float ab = std::atan2(glm::dot(pb, bitangent), glm::dot(pb, tangent));
				return aa < ab;
				});
			std::vector<glm::vec3> pentagon;
			for (int j : veinsI) pentagon.push_back(puntTruncat(i, j));
			afegeixCara(pentagon, true);
		}

		// Guardem el tall entre pentàgons negres i hexàgons blancs.
		vertexCountNegres = static_cast<GLsizei>(data.size());

		// Els 20 hexàgons blancs al voltant de les cares triangulars.
		for (const auto& face : faces) {
			std::vector<glm::vec3> hexagon;
			for (int e = 0; e < 3; ++e) {
				const int a = face[e], b = face[(e + 1) % 3];
				hexagon.push_back(puntTruncat(a, b));
				hexagon.push_back(puntTruncat(b, a));
			}
			afegeixCara(hexagon, false);
		}

		vertexCount = static_cast<GLsizei>(data.size());
		glGenVertexArrays(1, &vao);
		glGenBuffers(1, &vbo);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STATIC_DRAW);
		const GLsizei stride = static_cast<GLsizei>(sizeof(Vertex));
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(GLfloat)));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(7 * sizeof(GLfloat)));
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(10 * sizeof(GLfloat)));
		for (GLuint a = 0; a < 4; ++a) glEnableVertexAttribArray(a);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	bool material[5] = { false,true,true,false,true };
	glUniform1i(glGetUniformLocation(sh, "textur"), GL_FALSE);
	glUniform1i(glGetUniformLocation(sh, "modulate"), GL_TRUE);

	const glm::quat q(f.rotW, f.rotX, f.rotY, f.rotZ);
	const float radiVisual = FutbolBillar::radi * 0.78f; // 22% més petita visualment
	glm::mat4 model = glm::translate(base, glm::vec3(f.p[0].x, f.p[0].y, 0.16f + radiVisual));
	model *= glm::mat4_cast(q);
	model = glm::scale(model, glm::vec3(radiVisual));
	glUniformMatrix4fv(glGetUniformLocation(sh, "modelMatrix"), 1, GL_FALSE, &model[0][0]);

	glBindVertexArray(vao);

	// Dos lots amb color de material: no depenem que el shader llegeixi in_Color.
	CColor negre = { 0.018f,0.022f,0.028f,1.0f };
	SeleccionaColorMaterial(sh, negre, material);
	glDrawArrays(GL_TRIANGLES, 0, vertexCountNegres);

	CColor blanc = { 0.96f,0.96f,0.94f,1.0f };
	SeleccionaColorMaterial(sh, blanc, material);
	glDrawArrays(GL_TRIANGLES, vertexCountNegres, vertexCount - vertexCountNegres);

	glBindVertexArray(0);
}

static void DibuixaEstadiFutbol(GLuint sh, const glm::mat4& base, const FutbolBillar& f, bool mostrarTacFutbol, COBJModel* tacOBJ = nullptr)
{
	auto cub = [&](float x, float y, float z, float a, float b, float c, float r, float g, float bl, bool llum = false) {
		UAB_Cub(sh, base, glm::vec3(x, y, z), glm::vec3(a, b, c), r, g, bl, llum);
		};
	auto linia = [&](float x, float y, float a, float b) {cub(x, y, 0.153f, a, b, 0.007f, 0.88f, 0.95f, 0.91f); };
	// Stadium: open roof, stepped stands, floodlights and illuminated entry arches.
	cub(0, 0, -2.80f, 29, 22, 0.55f, 0.08f, 0.11f, 0.19f);
	cub(0, 0, -2.47f, 13, 7.8f, 0.12f, 0.19f, 0.25f, 0.34f);
	static GLuint cartell = 0;
	if (!cartell)cartell = UAB_CarregaTextura("textures/vgi_orbital_sign.png");
	for (int s = -1; s <= 1; s += 2) {
		// Grades nord i sud: sis fileres, mes properes al terreny.
		for (int k = 0; k < 6; ++k) {
			const float y = s * (4.15f + k * 0.92f), z = -2.1f + k * 0.62f;
			cub(0, y, z, 21, 0.92f, 0.55f, 0.13f, 0.18f, 0.27f);
			// Escales centrals: deixem el passadis lliure de seients i public.
			cub(0, y, z + 0.31f, 1.10f, 0.89f, 0.08f, 0.38f, 0.42f, 0.48f);
			for (int x = -6; x <= 6; ++x) {
				if (x == 0) continue;
				const float px = x * 1.55f;
				const auto& kit = EquipacionsFutbol::obte(f.equipacio[x < 0 ? 0 : 1]);
				const float* tint = kit.ratlles && (x + k + 6) % 2 == 0 ? kit.accent : kit.principal;
				const float r = tint[0], g = tint[1], bl = tint[2];
				cub(px, y + s * 0.20f, z + 0.39f, 0.76f, 0.48f, 0.17f, r * 0.65f, g * 0.65f, bl * 0.65f);
				// Animacio determinista, desfasada per persona; sense modificar la fisica.
				const float fase = f.temps * (4.4f + 0.17f * ((x + 6) % 4)) + x * 1.37f + k * 0.81f + s * 0.54f;
				const float impuls = (std::max)(0.0f, std::sin(fase));
				const float salt = (f.esperaGol > 0.0f ? 0.32f : 0.17f) * impuls;
				const float peu = z + 0.29f + salt;
				const float py = y - s * 0.08f;
				const bool clar = ((x + k + 6) % 3) != 0;
				cub(px, py, peu + 0.15f, 0.24f, 0.19f, 0.30f, 0.12f, 0.15f, 0.22f);
				cub(px, py, peu + 0.39f, 0.36f, 0.22f, 0.30f, r, g, bl);
				TemaForma(sh, base, glm::vec3(px, py, peu + 0.67f), glm::vec3(0.25f, 0.24f, 0.26f),
					clar ? CColor{ 0.88f,0.65f,0.45f,1.0f } : CColor{ 0.52f,0.32f,0.20f,1.0f }, true);
				// Bracos aixecats durant el salt; un sol cub per a tots dos.
				cub(px, py, peu + 0.44f + 0.22f * impuls, 0.61f, 0.12f, 0.11f, r, g, bl);
			}
			cub(0, y - s * 0.46f, z + 0.28f, 21, 0.045f, 0.045f, 0.10f, 0.62f, 1, true);
		}
		cub(0, s * 10.5f, 2.4f, 26, 0.4f, 10, 0.08f, 0.12f, 0.20f);
		cub(s * 13.5f, 0, 2.4f, 0.4f, 21, 10, 0.09f, 0.13f, 0.22f);
		cub(s * 12.9f, 0, 2.2f, 0.20f, 8.8f, 3.6f, 0.025f, 0.05f, 0.10f);
		UAB_Panell(sh, base, cartell, glm::vec3(s * 12.77f, s * 4.2f, 0.625f), glm::vec3(0, -s * 8.4f, 0), glm::vec3(0, 0, 3.15f));
		for (int k = -2; k <= 2; ++k) {
			cub(k * 4.4f, s * 9.9f, 3.5f, 0.20f, 0.25f, 6.2f, 0.27f, 0.37f, 0.48f);
			cub(k * 4.4f, s * 9.65f, 6.2f, 2.1f, 0.42f, 0.34f, 0.73f, 0.88f, 1, true);
		}
	}
	// New football-only table with two goal openings. Classic Blender is untouched.
	cub(0, 0, -0.43f, 11.1f, 5.7f, 0.86f, 0.075f, 0.11f, 0.18f);
	for (int s = -1; s <= 1; s += 2)for (int t = -1; t <= 1; t += 2)
		cub(s * 3.95f, t * 1.85f, -1.55f, 0.7f, 0.7f, 1.8f, 0.12f, 0.17f, 0.24f);
	cub(0, 0, 0.04f, 9.68f, 4.68f, 0.20f, 0.035f, 0.32f, 0.14f);
	for (int i = 0; i < 10; ++i) cub(-4.84f + (i + 0.5f) * 0.968f, 0, 0.145f, 0.968f, 4.68f, 0.009f, 0.045f, i % 2 ? 0.37f : 0.30f, 0.15f);
	linia(0, 0, 0.035f, 4.55f); linia(0, 2.25f, 9.5f, 0.028f); linia(0, -2.25f, 9.5f, 0.028f);
	for (int s = -1; s <= 1; s += 2) {
		// Each goal and corner flag takes the defending team's main color.
		const auto& kit = EquipacionsFutbol::obte(f.equipacio[s < 0 ? 0 : 1]);
		const float pr = kit.principal[0], pg = kit.principal[1], pb = kit.principal[2];
		linia(s * 4.72f, 0, 0.03f, 4.5f); linia(s * 3.45f, 0, 0.026f, 2.60f);
		linia(s * 4.085f, 1.30f, 1.27f, 0.026f); linia(s * 4.085f, -1.30f, 1.27f, 0.026f);
		cub(0, s * 2.47f, 0.31f, 10.5f, 0.26f, 0.38f, 0.10f, 0.15f, 0.24f);
		cub(0, s * 2.60f, 0.49f, 10.5f, 0.045f, 0.045f, 0.14f, 0.75f, 1, true);
		for (int t = -1; t <= 1; t += 2) {
			cub(s * 4.97f, t * 1.595f, 0.31f, 0.26f, 1.49f, 0.38f, 0.10f, 0.15f, 0.24f);
			cub(s * 4.84f, t * 0.85f, 0.60f, 0.08f, 0.08f, 0.90f, pr, pg, pb);
			cub(s * 5.50f, t * 0.85f, 0.60f, 0.055f, 0.055f, 0.90f, pr * 0.80f, pg * 0.80f, pb * 0.80f);
			cub(s * 5.17f, t * 0.85f, 1.04f, 0.70f, 0.05f, 0.05f, pr, pg, pb);
			for (int k = 0; k < 5; ++k)cub(s * (4.88f + k * 0.15f), t * 0.85f, 0.60f, 0.012f, 0.012f, 0.88f, 0.54f, 0.65f, 0.73f);
		}
		cub(s * 5.17f, 0, 0.04f, 0.70f, 1.72f, 0.20f, 0.075f, 0.21f, 0.13f);
		cub(s * 4.84f, 0, 1.04f, 0.08f, 1.78f, 0.08f, pr, pg, pb);
		cub(s * 5.50f, 0, 1.04f, 0.05f, 1.75f, 0.05f, pr, pg, pb);
		for (int i = 0; i <= 10; ++i)cub(s * 5.50f, -0.85f + i * 0.17f, 0.60f, 0.014f, 0.014f, 0.88f, 0.66f, 0.76f, 0.82f);
		for (int i = 0; i <= 5; ++i)cub(s * 5.50f, 0, 0.18f + i * 0.17f, 0.014f, 1.70f, 0.014f, 0.66f, 0.76f, 0.82f);
		cub(s * 5.37f, 0, 0.148f, 0.18f, 1.60f, 0.009f, pr, pg, pb);
		// Dos banderins per extrem, sobre la banda exterior (sense collider).
		for (int t = -1; t <= 1; t += 2) {
			const float fx = s * 4.72f, fy = t * 2.56f;
			cub(fx, fy, 0.53f, 0.12f, 0.10f, 0.06f, 0.10f, 0.15f, 0.24f);
			cub(fx, fy, 0.86f, 0.027f, 0.027f, 0.68f, 0.96f, 0.96f, 0.92f);
			const float gir = (s < 0 ? 0.0f : 3.14159265f) + 0.20f * std::sin(f.temps * 4.0f + t * 1.2f);
			const glm::mat4 flag = glm::rotate(glm::translate(base, glm::vec3(fx, fy, 1.10f)), gir, glm::vec3(0, 0, 1));
			UAB_Cub(sh, flag, glm::vec3(0.075f, 0, 0), glm::vec3(0.15f, 0.018f, 0.18f), 1.0f, 0.80f, 0.12f);
			UAB_Cub(sh, flag, glm::vec3(0.225f, 0, 0), glm::vec3(0.15f, 0.018f, 0.18f), pr, pg, pb);
		}
	}
	for (int i = 0; i < 48; ++i) {
		float a = i * 6.2831853f / 48.f;
		glm::mat4 m = glm::translate(base, glm::vec3(0.65f * std::cos(a), 0.65f * std::sin(a), 0.157f));
		m = glm::rotate(m, a + 1.5707963f, glm::vec3(0, 0, 1));
		UAB_Cub(sh, m, glm::vec3(0), glm::vec3(0.09f, 0.024f, 0.008f), 0.9f, 0.97f, 0.92f);
	}
	DibuixaPilotaFutbol(sh, base, f);
	for (int i = 0; i < 11; ++i) {
		const auto p = f.p[i];
		if (i != 0) DibuixaJugadorFutbol(sh, base, f, i);
	}
	DibuixaCelebracioFutbol(sh, base, f);
	if (mostrarTacFutbol && !f.moviment && f.esperaGol <= 0 && !f.guanyador) {
		DibuixaPrediccioFutbol(sh, base, f);
		const auto p = f.p[f.seleccio];
		// VGI_FUTBOL_ANELL_V56: anell continu, sense linia de trajectoria.
		const float pulsacio = 0.82f + 0.18f * std::sin(f.temps * 5.0f);
		for (int k = 0; k < 40; ++k) {
			const float a = k * 6.2831853f / 40.0f;
			const glm::mat4 arc = glm::rotate(glm::translate(base, glm::vec3(p.x + 0.22f * std::cos(a), p.y + 0.22f * std::sin(a), 0.161f)), a + 1.5707963f, glm::vec3(0, 0, 1));
			UAB_Cub(sh, arc, glm::vec3(0), glm::vec3(0.037f, 0.021f, 0.011f), 1.0f, 0.78f * pulsacio, 0.19f, true);
		}
		// VGI_FUTBOL_TAC_09: mateix material, model i altura que el billar classic.
		// L'anell lluminos anterior no ha de deixar el tac en mode emissiu.
		const CColor colorTac = { 1.0f, 1.0f, 1.0f, 1.0f };
		bool materialTac[5] = { false, true, true, false, true };
		SeleccionaColorMaterial(sh, colorTac, materialTac);
		glActiveTexture(GL_TEXTURE0);
		glm::mat4 baseTac = glm::translate(base, glm::vec3(p.x, p.y, 0.25f));
		baseTac = glm::rotate(baseTac, f.angle, glm::vec3(0, 0, 1));
		// Mateix recorregut visual de carrega que el classic (forca normalitzada).
		const float forcaVisual = (std::max)(0.0f, (std::min)(1.0f, f.forca));
		const float reculadaTac = f.carregant ? 0.04f + 3.5f * forcaVisual * 0.30f : 0.0f;
		// Conservem la separacio addicional pel radi de la fitxa de futbol.
		DibuixaTacComu(sh, baseTac, reculadaTac, 0.05f, 0.10f, tacOBJ);
		// VGI V5: the simulated path replaces the straight aiming guide.
	}
}

static void DibuixaPoliliniaGuiaBillar(GLuint sh_programID, const glm::mat4& base,
	const glm::vec2* punts, int numPunts, float altura,
	const CColor& color, float amplada, bool material[5])
{
	if (punts == nullptr || numPunts < 2 || numPunts > 64) return;

	const float mitjaAmplada = amplada * 0.5f;
	glm::vec2 direccions[64] = {};
	glm::vec2 normals[64] = {};
	for (int i = 0; i < numPunts - 1; ++i)
	{
		const glm::vec2 delta = punts[i + 1] - punts[i];
		const float longitud = glm::length(delta);
		if (longitud < 0.0001f) return;
		direccions[i] = delta / longitud;
		normals[i] = glm::vec2(-direccions[i].y, direccions[i].x);
	}

	glm::vec2 offsetsEsquerra[64] = {};
	const bool tancada = glm::length(punts[0] - punts[numPunts - 1]) < 0.0001f;
	auto calculaMiter = [&](int segmentAnterior, int segmentSeguent) -> glm::vec2
		{
			glm::vec2 miter = normals[segmentAnterior] + normals[segmentSeguent];
			const float longitudMiter = glm::length(miter);
			if (longitudMiter < 0.0001f) return normals[segmentSeguent] * mitjaAmplada;
			miter /= longitudMiter;
			const float denominador = (std::max)(0.25f, glm::dot(miter, normals[segmentSeguent]));
			const float llargadaMiter = (std::min)(mitjaAmplada / denominador, mitjaAmplada * 3.0f);
			return miter * llargadaMiter;
		};
	if (tancada)
	{
		for (int i = 0; i < numPunts - 1; ++i)
		{
			const int anterior = (i == 0) ? numPunts - 2 : i - 1;
			offsetsEsquerra[i] = calculaMiter(anterior, i);
		}
		offsetsEsquerra[numPunts - 1] = offsetsEsquerra[0];
	}
	else if (numPunts == 2)
	{
		offsetsEsquerra[0] = normals[0] * mitjaAmplada;
		offsetsEsquerra[1] = normals[0] * mitjaAmplada;
	}
	else
	{
		offsetsEsquerra[0] = normals[0] * mitjaAmplada;
		for (int i = 1; i < numPunts - 1; ++i)
			offsetsEsquerra[i] = calculaMiter(i - 1, i);
		offsetsEsquerra[numPunts - 1] = normals[numPunts - 2] * mitjaAmplada;
	}

	// Geometria continua: cada tram comparteix els seus vertices amb el seguent.
	GLfloat vertices[64 * 6 * 12] = {};
	int vertexCount = 0;
	auto afegeixVertex = [&](const glm::vec2& p)
		{
			const int k = vertexCount++ * 12;
			vertices[k + 0] = p.x;
			vertices[k + 1] = p.y;
			vertices[k + 2] = altura;
			vertices[k + 3] = 1.0f;
			vertices[k + 4] = 1.0f;
			vertices[k + 5] = 1.0f;
			vertices[k + 6] = 1.0f;
			vertices[k + 7] = 0.0f;
			vertices[k + 8] = 0.0f;
			vertices[k + 9] = 1.0f;
			vertices[k + 10] = 0.0f;
			vertices[k + 11] = 0.0f;
		};

	for (int i = 0; i < numPunts - 1; ++i)
	{
		const glm::vec2 aEsquerra = punts[i] + offsetsEsquerra[i];
		const glm::vec2 aDreta = punts[i] - offsetsEsquerra[i];
		const glm::vec2 bEsquerra = punts[i + 1] + offsetsEsquerra[i + 1];
		const glm::vec2 bDreta = punts[i + 1] - offsetsEsquerra[i + 1];

		afegeixVertex(aEsquerra);
		afegeixVertex(aDreta);
		afegeixVertex(bEsquerra);
		afegeixVertex(bEsquerra);
		afegeixVertex(aDreta);
		afegeixVertex(bDreta);
	}

	static GLuint vao = 0;
	static GLuint vbo = 0;
	if (vao == 0)
	{
		glGenVertexArrays(1, &vao);
		glGenBuffers(1, &vbo);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		const GLsizei stride = static_cast<GLsizei>(12 * sizeof(GLfloat));
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(0));
		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(GLfloat)));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(7 * sizeof(GLfloat)));
		glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(10 * sizeof(GLfloat)));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glEnableVertexAttribArray(3);
	}
	else
	{
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
	}

	glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertexCount * 12 * sizeof(GLfloat)), vertices, GL_DYNAMIC_DRAW);
	glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
	glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_FALSE);
	glUniform1i(glGetUniformLocation(sh_programID, "flag_invert_y"), GL_FALSE);
	SeleccionaColorMaterial(sh_programID, color, material);
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &base[0][0]);
	glDrawArrays(GL_TRIANGLES, 0, vertexCount);
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// Cercle de la bola fantasma: el radi coincideix amb el de la bola blanca.
static void DibuixaCercleGuiaBillar(GLuint sh_programID, const glm::mat4& base,
	const glm::vec2& centre, float radi, float altura, const CColor& color,
	float amplada, bool material[5])
{
	const int segments = 48;
	glm::vec2 punts[segments + 1];
	for (int i = 0; i <= segments; ++i)
	{
		const float angle = 6.28318530718f * static_cast<float>(i) / static_cast<float>(segments);
		punts[i] = centre + glm::vec2(std::cos(angle), std::sin(angle)) * radi;
	}
	DibuixaPoliliniaGuiaBillar(sh_programID, base, punts, segments + 1, altura, color, amplada, material);
}

void dibuixa(GLuint sh_programID, char obj, glm::mat4 MatriuTG, GLuint texturesBoles[16],
	float posicioBolaBlancaX, float posicioBolaBlancaY, glm::mat4 rotacioBolaBlanca,
	bool bolaBlancaActiva, const glm::vec2 posicioBolesColor[15],
	const glm::mat4 rotacioBolesColor[15], const bool bolesColorActives[15], float angleTac, float desplacamentTac, bool mostrarTac, const float enfonsamentTronera[16], bool mostrarLiniaBlanca, COBJModel* taulaOBJ, bool modeEscacs, const FutbolBillar* futbol, bool mostrarTacFutbol,
	const PrediccioTirBillar* prediccioTir, ControladorSkinBlanca* skinBlanca, bool maEscacs, int tornEscacs, bool superiorEscacs, COBJModel* tacOBJ)
{
	glm::mat4 NormalMatrix(1.0), ModelMatrix(1.0); // TransMatrix(1.0); // ScaleMatrix(1.0), RotMatrix(1.0);
	GLdouble tras[3]; //Sierpinski Sponge

	tras[0] = 0.0;	tras[1] = 0.0; tras[2] = 0.0;

	switch (obj)
	{

		// Cub
	case CUB:
		ModelMatrix = glm::scale(MatriuTG, vec3(5.0f, 5.0f, 5.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE);	//draw_TriVAO_Object(GLUT_CUBE);  //glutSolidCube(1.0);
		break;

		// Billar
	case BILLAR:
	{
		if (futbol) { DibuixaEstadiFutbol(sh_programID, MatriuTG, *futbol, mostrarTacFutbol, tacOBJ); break; }
		if (modeEscacs) EscacsSala(sh_programID, MatriuTG);
		else {
			const char* temaSkin = skinBlanca ? ControladorSkinBlanca::NomSkin(skinBlanca->SkinActual()) : "";
			if (std::strcmp(temaSkin, "Pingui") == 0) DibuixaEntornSkin(sh_programID, MatriuTG, true);
			else if (std::strcmp(temaSkin, "Armadillo") == 0) DibuixaEntornSkin(sh_programID, MatriuTG, false);
			else if (std::strcmp(temaSkin, "Tortuga") == 0) DibuixaPlatjaTortuga(sh_programID, MatriuTG);
			else DibuixaClubClassicV2(sh_programID, MatriuTG);
		}

		// Restablim l'estat del shader despres del decorat lluminos.

		CColor blancModel = { 1.0f, 1.0f, 1.0f, 1.0f };

		bool materialModel[5] = { false, true, true, true, true };

		SeleccionaColorMaterial(sh_programID, blancModel, materialModel);

		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);

		glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 0);
		if (taulaOBJ != nullptr)
		{
			glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
			glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 0);
			glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &MatriuTG[0][0]);
			taulaOBJ->draw_TriVAO_OBJ(sh_programID);
		}
		else
		{
			// 1. Dibuixar el tapete de la mesa de billar (SENSE textura)
			CColor verd;
			verd.r = 0.0f; verd.g = 0.6f; verd.b = 0.15f; verd.a = 1.0f;
			bool materialTapet[5] = { false, true, true, false, true };
			SeleccionaColorMaterial(sh_programID, verd, materialTapet);

			glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);

			ModelMatrix = glm::scale(MatriuTG, vec3(10.0f, 5.0f, 0.3f));
			glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
			draw_TriEBO_Object(GLUT_CUBE);

			// 1.5. Calaix / Base inferior de la taula (lleugerament més gran per tapar qualsevol escletxa)
			CColor fustaBase;
			fustaBase.r = 0.35f; fustaBase.g = 0.17f; fustaBase.b = 0.05f; fustaBase.a = 1.0f;
			SeleccionaColorMaterial(sh_programID, fustaBase, materialTapet);

			ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 0.0f, -0.45f));
			ModelMatrix = glm::scale(ModelMatrix, vec3(10.15f, 5.15f, 0.7f));
			glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
			draw_TriEBO_Object(GLUT_CUBE);


			// 2. Marc de fusta exterior (6 bandes separades)
			CColor fusta;
			fusta.r = 0.4f; fusta.g = 0.2f; fusta.b = 0.07f; fusta.a = 1.0f;
			bool materialMarc[5] = { false, true, true, false, true };
			SeleccionaColorMaterial(sh_programID, fusta, materialMarc);

			// 4 Bandes llargues (Superior/Inferior, Esquerra/Dreta)
			float posXLlargues[4] = { -2.45f,  2.45f, -2.45f,  2.45f };
			float posYLlargues[4] = { 2.7f,   2.7f,  -2.7f,  -2.7f };
			for (int i = 0; i < 4; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(posXLlargues[i], posYLlargues[i], 0.15f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(4.1f, 0.4f, 0.6f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// 2 Bandes curtes (Laterals Esquerra i Dreta)
			float posXCurtes[2] = { -5.2f, 5.2f };
			for (int i = 0; i < 2; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(posXCurtes[i], 0.0f, 0.15f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.4f, 4.0f, 0.6f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// 2.2. Coixins verds interiors amb tall en angle (Bisel cap al forat)
			CColor verdCoixi;
			verdCoixi.r = 0.0f; verdCoixi.g = 0.5f; verdCoixi.b = 0.12f; verdCoixi.a = 1.0f;
			SeleccionaColorMaterial(sh_programID, verdCoixi, materialTapet);

			// Coixins llargs
			float posYCoixiLlarg[4] = { 2.42f, 2.42f, -2.42f, -2.42f };
			for (int i = 0; i < 4; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(posXLlargues[i], posYCoixiLlarg[i], 0.18f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(3.9f, 0.16f, 0.45f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// Coixins curts
			float posXCoixiCurt[2] = { -4.92f, 4.92f };
			for (int i = 0; i < 2; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(posXCoixiCurt[i], 0.0f, 0.18f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.16f, 3.8f, 0.45f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// Punts bisellats dels coixins (creen l'embut verd cap als forats com a la foto real)
			float biselX[12] = { -4.42f, -0.48f,  0.48f,  4.42f, -4.42f, -0.48f,  0.48f,  4.42f, -4.92f, -4.92f,  4.92f,  4.92f };
			float biselY[12] = { 2.42f,  2.42f,  2.42f,  2.42f, -2.42f, -2.42f, -2.42f, -2.42f,  1.92f, -1.92f,  1.92f, -1.92f };
			float biselRot[12] = { 35.0f, -35.0f, 35.0f, -35.0f, -35.0f, 35.0f, -35.0f, 35.0f, -35.0f, 35.0f, 35.0f, -35.0f };
			for (int i = 0; i < 12; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(biselX[i], biselY[i], 0.18f));
				ModelMatrix = glm::rotate(ModelMatrix, radians(biselRot[i]), vec3(0.0f, 0.0f, 1.0f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.18f, 0.16f, 0.45f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// 2.3. Cantonades i proteccions metàl·liques (en color gris RGB personalitzable)
			CColor grisEsquines;
			grisEsquines.r = 0.5f; grisEsquines.g = 0.5f; grisEsquines.b = 0.5f; grisEsquines.a = 1.0f; // RGB de gris (pots modificar aquests tres números entre 0.0f i 1.0f)
			bool materialMetal[5] = { false, true, true, true, true };
			SeleccionaColorMaterial(sh_programID, grisEsquines, materialMetal);

			// Peces metàl·liques en L per a les 4 cantonades exteriors
			float extX[4] = { -4.95f,  4.95f, -4.95f,  4.95f };
			float extY[4] = { 2.7f,   2.7f,  -2.7f,  -2.7f };
			for (int i = 0; i < 4; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(extX[i], extY[i], 0.15f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.9f, 0.4f, 0.6f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}
			float extX2[4] = { -5.2f,  5.2f, -5.2f,  5.2f };
			float extY2[4] = { 2.25f, 2.25f, -2.25f, -2.25f };
			for (int i = 0; i < 4; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(extX2[i], extY2[i], 0.15f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.4f, 0.5f, 0.6f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

			// 2 Peces metàl·liques per als forats centrals (A la seva posició original però en gris)
			CColor grisFosc;
			grisFosc.r = 0.45f; grisFosc.g = 0.45f; grisFosc.b = 0.45f; grisFosc.a = 1.0f;
			SeleccionaColorMaterial(sh_programID, grisFosc, materialMetal);

			float centY[2] = { 2.8f, -2.8f }; // Posició original cap enrere
			for (int i = 0; i < 2; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, centY[i], 0.155f));
				ModelMatrix = glm::scale(ModelMatrix, vec3(1.0f, 0.25f, 0.55f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}


			// 2.4. Els 6 forats negres (Mida reduïda i vores suaus sense pics laterals)
			{
				CColor negreTronera;
				negreTronera.r = 0.0f; negreTronera.g = 0.0f; negreTronera.b = 0.0f; negreTronera.a = 1.0f;
				bool materialForat[5] = { false, true, true, false, true };
				SeleccionaColorMaterial(sh_programID, negreTronera, materialForat);

				float zForat = 0.18f;      // Lligerament per sobre del tapet verd
				float gruixForat = 0.04f;  // Gruix pla

				// A. 4 TRONERES DE LES CANTONADES (Més compactes i sense cantonades sortints)
				float sigX[4] = { -1.0f,  1.0f, -1.0f,  1.0f };
				float sigY[4] = { 1.0f,  1.0f, -1.0f, -1.0f };

				for (int i = 0; i < 4; i++) {
					// 1. Fons recte superior/inferior (recollit dins del marge per no fer pics)
					ModelMatrix = glm::translate(MatriuTG, vec3(sigX[i] * 4.76f, sigY[i] * 2.42f, zForat));
					ModelMatrix = glm::scale(ModelMatrix, vec3(0.48f, 0.16f, gruixForat));
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					draw_TriEBO_Object(GLUT_CUBE);

					// 2. Fons recte lateral (recollit contra la paret grisa exterior)
					ModelMatrix = glm::translate(MatriuTG, vec3(sigX[i] * 4.92f, sigY[i] * 2.26f, zForat));
					ModelMatrix = glm::scale(ModelMatrix, vec3(0.16f, 0.48f, gruixForat));
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					draw_TriEBO_Object(GLUT_CUBE);

					// 3. Boca circular reduïda (escala 1.14f en lloc de 1.28f) amb contorn net
					ModelMatrix = glm::translate(MatriuTG, vec3(sigX[i] * 4.72f, sigY[i] * 2.22f, zForat));
					ModelMatrix = glm::scale(ModelMatrix, vec3(1.14f, 1.14f, gruixForat));
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					draw_TriEBO_Object(GLU_SPHERE);
				}

				// B. 2 TRONERES LATERALS CENTRALS (Unió tangent sense esglaons laterals)
				float sigCentY[2] = { 1.0f, -1.0f };

				for (int i = 0; i < 2; i++) {
					// 1. Fons rectangular d'amplada idèntica al diàmetre de l'esfera (0.78f)
					ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, sigCentY[i] * 2.51f, zForat));
					ModelMatrix = glm::scale(ModelMatrix, vec3(0.78f, 0.34f, gruixForat));
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					draw_TriEBO_Object(GLUT_CUBE);

					// 2. Semicercle reduït (escala 1.56f = diàmetre 0.78f) centrat just a la vora del rectangle
					ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, sigCentY[i] * 2.34f, zForat));
					ModelMatrix = glm::scale(ModelMatrix, vec3(1.56f, 1.40f, gruixForat));
					glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
					draw_TriEBO_Object(GLU_SPHERE);
				}
			}

			// 3. Les 4 potes de la taula
			CColor fustaPota;
			fustaPota.r = 0.35f; fustaPota.g = 0.18f; fustaPota.b = 0.05f; fustaPota.a = 1.0f;
			bool materialPota[5] = { false, true, true, false, true };
			SeleccionaColorMaterial(sh_programID, fustaPota, materialPota);

			float posX[4] = { -4.2f,  4.2f, -4.2f,  4.2f };
			float posY[4] = { 2.0f,  2.0f, -2.0f, -2.0f };
			float alturaZ = -2.0f;

			for (int i = 0; i < 4; i++) {
				ModelMatrix = glm::translate(MatriuTG, vec3(posX[i], posY[i], alturaZ));
				ModelMatrix = glm::scale(ModelMatrix, vec3(0.6f, 0.6f, 4.0f));
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
				draw_TriEBO_Object(GLUT_CUBE);
			}

		}

		bool materialBola[5] = { false, true, true, true, true };
		float escalaBola = 0.55f;
		if (modeEscacs) EscacsTapet(sh_programID, MatriuTG, taulaOBJ != nullptr); float alturaTapetZ = 0.25f;

		// ACTIVAR TEXTURES PER A LES BOLES
		glActiveTexture(GL_TEXTURE0);
		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_TRUE);
		glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 1);
		glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_TRUE);

		// 4. Definici de la Bola Blanca (Cue Ball)
		if (bolaBlancaActiva)
		{
			// SKIN de la bola blanca: nomes decideix COM es dibuixa. La fisica (posicio, radi, collider) no es toca.
			bool dibuixadaPerSkin = false;
			if (modeEscacs) {
				// VGI_BOLA_REIAL_V54: 15% mes gran visualment; collider original.
				const float f = 1.0f - 0.80f * enfonsamentTronera[0];
				const float radiExtra = 0.0165f;
				// VGI_ESCACS_TORN_V59: jugador 1 blanc, jugador 2 negre.
				static GLint texturesReials[2] = { -1,-1 };
				const int indexReial = tornEscacs == 2 ? 1 : 0;
				if (texturesReials[indexReial] < 0) {
					const GLint id = loadIMA_SOIL(indexReial == 0 ? "textures/escacs_bola_reial_v54.png" : "textures/escacs_bola_reial_negra_v59.png");
					texturesReials[indexReial] = id > 0 ? id : 0;
				}
				const GLint texturaReial = texturesReials[indexReial];
				CColor ivori = texturaReial > 0 ? CColor{ 1,1,1,1 } :
					(indexReial == 0 ? CColor{ 1.0f,0.98f,0.92f,1 } : CColor{ 0.055f,0.07f,0.10f,1 });
				SeleccionaColorMaterial(sh_programID, ivori, materialBola);
				glActiveTexture(GL_TEXTURE0);
				glUniform1i(glGetUniformLocation(sh_programID, "textur"), texturaReial > 0 ? GL_TRUE : GL_FALSE);
				glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 1);
				glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_TRUE);
				if (texturaReial > 0) glBindTexture(GL_TEXTURE_2D, (GLuint)texturaReial);
				glm::mat4 reial = glm::translate(MatriuTG, glm::vec3(posicioBolaBlancaX,
					posicioBolaBlancaY, alturaTapetZ + radiExtra * f - 0.30f * enfonsamentTronera[0]));
				reial = reial * rotacioBolaBlanca;
				reial = glm::rotate(reial, radians(90.0f), vec3(0, 0, 1));
				reial = glm::rotate(reial, radians(180.0f), vec3(1, 0, 0));
				reial = glm::scale(reial, glm::vec3(escalaBola * 1.15f * f));
				// VGI_ESCACS_V510: doble contorn de silueta, sense disc ni canvi de collider.
				// Inverted hull: nomes cares posteriors, la bola real tapa el centre.
				if (enfonsamentTronera[0] <= 0.0f && glIsEnabled(GL_DEPTH_TEST)) {
					const GLboolean cullActiu = glIsEnabled(GL_CULL_FACE);
					GLint modeCull = GL_BACK;
					glGetIntegerv(GL_CULL_FACE_MODE, &modeCull);
					glEnable(GL_CULL_FACE);
					glCullFace(GL_FRONT);
					glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
					bool matVora[5] = { true,false,false,false,true };
					const CColor colorsVora[2] = { { 0.10f,0.08f,0.045f,1 },{ 0.99f,0.76f,0.24f,1 } };
					const float escalesVora[2] = { 1.19f,1.11f };
					for (int k = 0; k < 2; ++k) {
						CColor colorVora = colorsVora[k];
						SeleccionaColorMaterial(sh_programID, colorVora, matVora);
						glm::mat4 vora = glm::scale(reial, glm::vec3(escalesVora[k]));
						glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &vora[0][0]);
						draw_TriEBO_Object(GLU_SPHERE);
					}
					glCullFace((GLenum)modeCull);
					if (!cullActiu) glDisable(GL_CULL_FACE);
					SeleccionaColorMaterial(sh_programID, ivori, materialBola);
					glUniform1i(glGetUniformLocation(sh_programID, "textur"), texturaReial > 0 ? GL_TRUE : GL_FALSE);
					if (texturaReial > 0) glBindTexture(GL_TEXTURE_2D, (GLuint)texturaReial);
				}
				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &reial[0][0]);
				draw_TriEBO_Object(GLU_SPHERE);
				// Pols daurat breu quan canvia el torn (nomes visual).
				static int tornAnterior = 0;
				static ULONGLONG iniciPols = 0;
				const ULONGLONG ara = GetTickCount64();
				if (tornAnterior != tornEscacs) {
					if (tornAnterior != 0) iniciPols = ara;
					tornAnterior = tornEscacs;
				}
				const float tPols = float(ara - iniciPols) / 650.0f;
				if (iniciPols != 0 && tPols < 1.0f && enfonsamentTronera[0] <= 0.0f) {
					const float r = 0.15f + 0.13f * tPols;
					const float llum = 1.0f - tPols;
					for (int k = 0; k < 24; ++k) {
						const float a = k * 0.261799388f;
						UAB_Cub(sh_programID, MatriuTG, glm::vec3(posicioBolaBlancaX + r * std::cos(a), posicioBolaBlancaY + r * std::sin(a), 0.17f),
							glm::vec3(0.020f * llum, 0.020f * llum, 0.010f), 1.0f, 0.78f, 0.20f, true);
					}
				}
				// Deixem l'estat esperat per les altres peces.
				glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_TRUE);
				dibuixadaPerSkin = true;
			}
			else if (!modeEscacs && skinBlanca != NULL)
			{
				ContextVisualBlanca ctxSkin;
				ctxSkin.matriuBase = MatriuTG;
				ctxSkin.centre = vec3(posicioBolaBlancaX, posicioBolaBlancaY, alturaTapetZ - 0.30f * enfonsamentTronera[0]);
				ctxSkin.rotacioFisica = rotacioBolaBlanca;
				ctxSkin.radi = 0.2f * escalaBola * (1.0f - 0.80f * enfonsamentTronera[0]);
				ctxSkin.angleApuntat = angleTac;
				ctxSkin.textura = texturesBoles[0];
				dibuixadaPerSkin = skinBlanca->Dibuixa(sh_programID, ctxSkin);
			}
			if (!dibuixadaPerSkin)
			{	// Reserva: la bola classica d'abans (sense skin)
				CColor blanc;
				blanc.r = 1.0f; blanc.g = 1.0f; blanc.b = 1.0f; blanc.a = 1.0f;
				SeleccionaColorMaterial(sh_programID, blanc, materialBola);

				glBindTexture(GL_TEXTURE_2D, texturesBoles[0]);

				// Dibuixem la bola blanca a la seva posicio actual
				glm::mat4 ModelMatrixBola = glm::translate(MatriuTG,
					vec3(posicioBolaBlancaX, posicioBolaBlancaY, alturaTapetZ - 0.30f * enfonsamentTronera[0]));

				// Primer apliquem el gir acumulat en els eixos del tapet XY.
				ModelMatrixBola = ModelMatrixBola * rotacioBolaBlanca;
				ModelMatrixBola = glm::rotate(ModelMatrixBola, radians(90.0f), vec3(0.0f, 0.0f, 1.0f));
				ModelMatrixBola = glm::rotate(ModelMatrixBola, radians(180.0f), vec3(1.0f, 0.0f, 0.0f));
				const float escalaVisual = escalaBola * (1.0f - 0.80f * enfonsamentTronera[0]);
				ModelMatrixBola = glm::scale(ModelMatrixBola, vec3(escalaVisual, escalaVisual, escalaVisual));

				glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrixBola[0][0]);
				draw_TriEBO_Object(GLU_SPHERE);
			}
		}

		// 5. Collocaci de les 15 boles de color
		int ordenRack[15] = {
			 1,          // Fila 1
			11,  3,      // Fila 2
			 5,  8, 12,  // Fila 3
			 6,  7, 13,  9, // Fila 4
			 2, 14,  4, 15, 10  // Fila 5
		};

		for (int i = 0; i < 15; ++i) {
			int numBola = ordenRack[i];
			int indiceBola = numBola - 1;
			if (!bolesColorActives[indiceBola]) continue; // La bola ja ha entrat en una tronera.

			if (modeEscacs) {
				int tipus = (numBola <= 7 ? numBola - 1 : numBola - 9); if (tipus == 6) tipus = 0;
				glm::mat4 p = glm::translate(MatriuTG, glm::vec3(posicioBolesColor[indiceBola].x, posicioBolesColor[indiceBola].y, 0.15f - 0.30f * enfonsamentTronera[numBola]));
				p = glm::scale(p, glm::vec3(1.0f - 0.80f * enfonsamentTronera[numBola]));
				// VGI_ESCACS_CONTRAST_V510: models 3D originals, una mica mes amples des de dalt.
				// V512: la mida de les peces es la mateixa a totes les cameres.
				if (!superiorEscacs || !EscacsSprite2D(sh_programID, p, tipus, numBola <= 7))
					EscacsPeca(sh_programID, p, tipus, numBola <= 7);
				// Shield indicator: luminous ring around the protected king.
				if (tipus == 5 && enfonsamentTronera[numBola] <= 0.0f) {
					const int inici = numBola <= 7 ? 1 : 9;
					int baixes = 0;
					for (int b = inici; b < inici + 7; ++b) if (b != numBola && !bolesColorActives[b - 1]) ++baixes;
					if (baixes < 2) for (int k = 0; k < 20; ++k) {
						const float a = k * 0.31415927f;
						UAB_Cub(sh_programID, p, glm::vec3((superiorEscacs ? 0.215f : 0.139f) * std::cos(a), (superiorEscacs ? 0.215f : 0.139f) * std::sin(a), 0.012f), glm::vec3(0.027f, 0.027f, 0.012f), 0.35f, 0.85f, 1.0f, true);
					}
				}
				continue;
			}
			CColor col;
			col.r = 1.0f; col.g = 1.0f; col.b = 1.0f; col.a = 1.0f;
			SeleccionaColorMaterial(sh_programID, col, materialBola);

			glBindTexture(GL_TEXTURE_2D, texturesBoles[numBola]);

			glm::mat4 ModelMatrixBola = glm::translate(MatriuTG,
				vec3(posicioBolesColor[indiceBola].x, posicioBolesColor[indiceBola].y,
					alturaTapetZ - 0.30f * enfonsamentTronera[numBola]));
			ModelMatrixBola = ModelMatrixBola * rotacioBolesColor[indiceBola];
			ModelMatrixBola = glm::rotate(ModelMatrixBola, radians(90.0f), vec3(0.0f, 0.0f, 1.0f));
			ModelMatrixBola = glm::rotate(ModelMatrixBola, radians(180.0f), vec3(1.0f, 0.0f, 0.0f));
			const float escalaVisual = escalaBola * (1.0f - 0.80f * enfonsamentTronera[numBola]);
			ModelMatrixBola = glm::scale(ModelMatrixBola, vec3(escalaVisual, escalaVisual, escalaVisual));

			glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrixBola[0][0]);
			draw_TriEBO_Object(GLU_SPHERE);
		}

		glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
		glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 0);


		// Classic: linia daurada transversal que indica on es pot col.locar la blanca.
		// Coincideix amb x=-3, la mateixa linia que utilitza el control de col.locacio.
		if (!modeEscacs && mostrarLiniaBlanca)
		{
			const float limitYColocacio = taulaOBJ != nullptr ? 2.04f : 2.20f;
			const glm::vec2 liniaColocacio[2] = {
				glm::vec2(-3.0f, -limitYColocacio),
				glm::vec2(-3.0f,  limitYColocacio)
			};
			const CColor dauratColocacio = { 1.0f, 0.72f, 0.12f, 1.0f };
			bool materialColocacio[5] = { false, true, true, false, true };
			DibuixaPoliliniaGuiaBillar(sh_programID, MatriuTG, liniaColocacio, 2,
				alturaTapetZ + 0.008f, dauratColocacio, 0.035f, materialColocacio);
		}

		// Classic only: gold ring around the required black-ball pocket.
		if (!modeEscacs && prediccioTir != NULL && prediccioTir->troneraNegra >= 0 && prediccioTir->troneraNegra < 6) {
			const bool blender = taulaOBJ != nullptr;
			const float x = blender ? 4.312f : 4.72f;
			const float y = blender ? 2.156f : 2.22f;
			const float mig = blender ? 2.252f : 2.34f;
			const glm::vec2 forats[6] = { { -x,y },{ 0.0f,mig },{ x,y },{ -x,-y },{ 0.0f,-mig },{ x,-y } };
			bool materialMarca[5] = { false, true, true, false, true };
			const CColor daurat = { 1.0f, 0.80f, 0.15f, 1.0f };
			const GLboolean profunditat = glIsEnabled(GL_DEPTH_TEST);
			glDisable(GL_DEPTH_TEST);
			DibuixaCercleGuiaBillar(sh_programID, MatriuTG, forats[prediccioTir->troneraNegra],
				0.32f, alturaTapetZ + 0.135f, daurat, 0.045f, materialMarca);
			if (profunditat) glEnable(GL_DEPTH_TEST);
		}

		// Guia d entrada a la bola fantasma, sortida de la bola objectiu i desviacio de la blanca.
		if (prediccioTir != NULL && prediccioTir->activa)
		{
			bool materialGuia[5] = { false, true, true, false, true };
			// Totes les guies: blanc al billar classic i blau al Chess Billar.
			const CColor blancGuia = { 1.0f, 1.0f, 1.0f, 1.0f };
			const CColor blauGuia = { 0.20f, 0.55f, 1.0f, 1.0f };
			const CColor vermellFalta = { 1.0f, 0.08f, 0.08f, 1.0f };
			const bool primerContacteIncorrecte =
				prediccioTir->hiHaContacte && !prediccioTir->contacteCorrecte;
			const CColor colorGuia = modeEscacs ? blauGuia : blancGuia;
			// Qualsevol primer contacte incorrecte es marca en vermell, tambe
			// al billar classic; nomes es mostra la guia d'aproximacio.
			const CColor colorAproximacio = primerContacteIncorrecte ? vermellFalta : colorGuia;
			const float alturaGuia = alturaTapetZ; // Les linies passen pel centre de les esferes.
			const GLboolean profunditatActiva = glIsEnabled(GL_DEPTH_TEST);
			glDisable(GL_DEPTH_TEST);

			// Linia 1: trajectoria real del centre de la blanca fins al centre de la bola fantasma.
			const glm::vec2 tramBlanca[2] = {
				prediccioTir->iniciAproximacio,
				prediccioTir->finalAproximacio
			};
			DibuixaPoliliniaGuiaBillar(sh_programID, MatriuTG,
				tramBlanca, 2, alturaGuia, colorAproximacio, 0.022f, materialGuia);

			// Linia 2: independent; surt del centre de la bola de color colpejada.
			if (prediccioTir->hiHaContacte && prediccioTir->contacteCorrecte &&
				glm::length(prediccioTir->finalSortida - prediccioTir->iniciSortida) > 0.0001f)
			{
				const glm::vec2 tramSortida[2] = {
					prediccioTir->iniciSortida,
					prediccioTir->finalSortida
				};
				DibuixaPoliliniaGuiaBillar(sh_programID, MatriuTG,
					tramSortida, 2, alturaGuia, colorGuia, 0.022f, materialGuia);
			}

			// Linia 3: desviacio curta de la blanca despres de l impacte.
			if (prediccioTir->hiHaDesviacioBlanca && !primerContacteIncorrecte)
			{
				const glm::vec2 tramDesviacio[2] = {
					prediccioTir->iniciDesviacioBlanca,
					prediccioTir->finalDesviacioBlanca
				};
				const CColor blancSuau = { 0.88f, 0.94f, 1.0f, 1.0f };
				DibuixaPoliliniaGuiaBillar(sh_programID, MatriuTG,
					tramDesviacio, 2, alturaGuia + 0.001f, colorGuia, 0.018f, materialGuia);
			}

			// Contorn de la bola fantasma: toca exactament la bola objectiu.
			if (prediccioTir->hiHaContacte && !primerContacteIncorrecte)
			{
				const CColor contornFantasma = { 0.92f, 0.96f, 1.0f, 1.0f };
				DibuixaCercleGuiaBillar(sh_programID, MatriuTG, prediccioTir->centreFantasma,
					0.11f, alturaGuia + 0.003f, colorGuia, 0.012f, materialGuia);
			}

			if (profunditatActiva) glEnable(GL_DEPTH_TEST);
		}

		if (mostrarTac && bolaBlancaActiva)
		{
			glm::mat4 baseTac = glm::translate(MatriuTG,
				vec3(posicioBolaBlancaX, posicioBolaBlancaY, alturaTapetZ));
			baseTac = glm::rotate(baseTac, angleTac, vec3(0.0f, 0.0f, 1.0f));

			CColor blancPunta = { 0.88f, 0.91f, 0.86f, 1.0f };
			CColor fustaTac = { 0.78f, 0.55f, 0.30f, 1.0f };
			CColor gomaTac = { 0.07f, 0.08f, 0.09f, 1.0f };
			CColor plataTac = { 0.65f, 0.68f, 0.68f, 1.0f };
			bool materialTac[5] = { false, true, true, true, true };

			// Tac comu per a totes dues skins dels escacs i per al classic.
			// VGI_ESCACS_TAC_10: la guia blava i els sprites no han de tenyir el tac.
			if (modeEscacs && superiorEscacs)
			{
				const CColor colorTacNeutre = { 1.0f, 1.0f, 1.0f, 1.0f };
				bool estatMaterialTac[5] = { false, true, true, false, true };
				SeleccionaColorMaterial(sh_programID, colorTacNeutre, estatMaterialTac);
				glActiveTexture(GL_TEXTURE0);
				glUniform1i(glGetUniformLocation(sh_programID, "textur"), GL_FALSE);
				glUniform1i(glGetUniformLocation(sh_programID, "texturaActiva"), 0);
				glUniform1i(glGetUniformLocation(sh_programID, "modulate"), GL_FALSE);
			}
			DibuixaTacComu(sh_programID, baseTac, desplacamentTac, modeEscacs ? 0.0165f : 0.0f, modeEscacs ? 0.0f : 0.10f, tacOBJ);
		}

	} break;




	case CUB_RGB:
		ModelMatrix = glm::scale(MatriuTG, vec3(5.0f, 5.0f, 5.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE_RGB);	//draw_TriVAO_Object(GLUT_CUBE_RGB); // glutSolidCubeRGB(1.0);
		break;

		// Esfera
	case ESFERA:
		ModelMatrix = glm::scale(MatriuTG, vec3(5.0f, 5.0f, 5.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLU_SPHERE); //draw_TriVAO_Object(GLU_SPHERE); //gluSphere(1.0, 40, 40);
		break;

		// Tetera
	case TETERA:
		ModelMatrix = MatriuTG;
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriVAO_Object(GLUT_TEAPOT); // glutSolidTeapot(1.0);
		break;
	}
}




// OBJECTE ARC
void arc(GLuint sh_programID, glm::mat4 MatriuTG, bool sw_mat[5])
{
	CColor col_object;
	glm::mat4 ModelMatrix(1.0);
	//glm::mat4 NormalMatrix(1.0);

// Definir VAO del Cub
	//glutSolidCube_VAO(1.0);

// Pota Esquerra
	ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 0.0f, 2.5f));
	ModelMatrix = glm::scale(ModelMatrix, vec3(1.0f, 1.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_CUBE); // drawSolidCube();	//  glutSolidCube(1.0);

	// Pota Dreta
	ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 5.0f, 2.5f));
	ModelMatrix = glm::scale(ModelMatrix, vec3(1.0f, 1.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_CUBE); //drawSolidCube();	//  glutSolidCube(1.0);

	// Travesser
	ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 2.5f, 5.5f));
	ModelMatrix = glm::rotate(ModelMatrix, radians(90.f), vec3(1.0f, 0.0f, 0.0f));
	ModelMatrix = glm::scale(ModelMatrix, vec3(1.0f, 1.0f, 6.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_CUBE);	//  glutSolidCube(1.0);

	// Esfera
	col_object.r = 0.0;		col_object.g = 1.0;		col_object.b = 1.0;		col_object.a = 1.0;	// Color blau clar
	SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
	ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 5.0f, 6.5f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_SPHERE); //gluSphere(0.5, 20, 20);

	// Tetera
	col_object.r = 1.0;		col_object.g = 1.0;		col_object.b = 0.0;		col_object.a = 1.0;	// Color groc
	SeleccionaColorMaterial(sh_programID, col_object, sw_mat);
	ModelMatrix = glm::translate(MatriuTG, vec3(0.0f, 0.0f, 6.0f));
	ModelMatrix = glm::rotate(ModelMatrix, radians(-90.f), vec3(0.0f, 0.0f, 1.0f));
	ModelMatrix = glm::rotate(ModelMatrix, radians(90.f), vec3(1.0f, 0.0f, 0.0f));
	ModelMatrix = glm::scale(ModelMatrix, vec3(0.25f, 0.25f, 0.25f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(sh_programID, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriVAO_Object(GLUT_TEAPOT); //glutSolidTeapot(1.0);
}


// Mar amb ondulacions
CVAO loadSea_VAO(CColor colorM)
{
	int i, j, step, it1, it2;
	double angle, delay, Nx;
	glm::mat4 ModelMatrix(1.0);
	//glm::mat4 NormalMatrix(1.0);

// VAO
	GLuint vaoId = 0; GLuint vboId = 0;
	CVAO seaVAO;
	seaVAO.vaoId = 0;	seaVAO.vboId = 0;	seaVAO.nVertexs = 0;
	std::vector <double> vertices, normals, colors, textures;	// Definici? vectors din?mics per a vertexs, normals i textures 
	vertices.resize(0);		normals.resize(0);		colors.resize(0);	textures.resize(0);			// Reinicialitzar vectors

	// Aigua amb ondulacions simulades a partir de normals sinusoidals
	step = 10; //step = 5;
	delay = 0;
	it1 = 0;

	//   SeleccionaMaterial(MAT_DEFAULT);	
	float h = 2 * PI * step / 500;
	for (j = -250; j < 250 - step; j = j + step)
	{
		delay = 1.0 * h * it1;

		it2 = 0;
		//glColor3f(0.5f, 0.4f, 0.9f);
		for (i = -250; i < 250 - step; i = i + step)
		{	//glBegin(GL_POLYGON);
			angle = 1.0 * it2 * h * 15;
			Nx = -cos(angle);
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i, j, 0);			// V?rtex P1
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(Nx);			normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(0.0);			textures.push_back(0.0);										// Vector Textures
			vertices.push_back(i);			vertices.push_back(j);			vertices.push_back(0.0);		// Vector Vertices

			angle = 1.0 * (it2 + 1.0) * h * 15;
			Nx = -cos(angle);
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i + step, j, 0);		// V?rtex P2
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(Nx);			normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(1.0);			textures.push_back(0.0);										// Vector Textures
			vertices.push_back(i + step);		vertices.push_back(j);			vertices.push_back(0.0);		// Vector Vertices

			angle = 1.0 * (it2 + 1.0) * h * 15;
			Nx = -cos(angle);
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i + step, j + step, 0);// V?rtex P3
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(Nx);			normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(1.0);			textures.push_back(1.0);										// Vector Textures
			vertices.push_back(i + step);		vertices.push_back(j + step);		vertices.push_back(0.0);		// Vector Vertices

			//glEnd();
// ----------------------- VAO
			//std::vector <int>::size_type nv = vertices.size();	// Tamany del vector vertices en elements.
			//draw_GL_TRIANGLES_VAO(vertices, normals, colors, textures);
			//vertices.resize(0);	normals.resize(0);	colors.resize(0);	textures.resize(0);	// Reinicialitzar vectors

			//glBegin(GL_POLYGON);
			angle = 1.0 * it2 * h * 15;
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i, j, 0);			// V?rtex P1
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(-cos(angle));	normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(1.0);			textures.push_back(1.0);										// Vector Textures
			vertices.push_back(i);			vertices.push_back(j);			vertices.push_back(0.0);		// Vector Vertices

			angle = 1.0 * (it2 + 1) * h * 15;
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i + step, j + step, 0);// V?rtex P2
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(-cos(angle));	normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(1.0);			textures.push_back(1.0);										// Vector Textures
			vertices.push_back(i + step);		vertices.push_back(j + step);	vertices.push_back(0.0);		// Vector Vertices

			angle = 1.0 * it2 * h * 15;
			//glNormal3f(-cos(angle), 0, 1);
			//glVertex3f(i, j + step, 0);		// V?rtex P3
			colors.push_back(colorM.r);		colors.push_back(colorM.g);		colors.push_back(colorM.b);		colors.push_back(colorM.a);  // Vector Colors
			normals.push_back(-cos(angle));	normals.push_back(0.0);			normals.push_back(1.0);			// Vector Normals
			textures.push_back(0.0);			textures.push_back(1.0);										// Vector Textures
			vertices.push_back(i);			vertices.push_back(j + step);		vertices.push_back(0.0);	// Vector Vertices

			//glEnd();

			it2++;
		}
		it1++;
	}
	// ----------------------- VAO
	std::vector <int>::size_type nv = vertices.size();	// Tamany del vector vertices en elements.

	// Creaci? d'un VAO i un VBO i c?rrega de la geometria. Guardar identificador VAO identificador VBO a struct CVAO.
	seaVAO = load_TRIANGLES_VAO(vertices, normals, colors, textures);

	seaVAO.nVertexs = (int)nv / 3;
	return seaVAO;
}


// OBJECTE TIE: FETS PER ALUMNES -----------------------------------------------------------------

// Objecte TIE
void tie(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	Motor(shaderId, MatriuTG, sw_mat);
	Alas(shaderId, MatriuTG, sw_mat);
	Canon(shaderId, MatriuTG, sw_mat);
	// Activar transpar?ncia
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	Cuerpo(shaderId, MatriuTG, sw_mat);
	Cabina(shaderId, MatriuTG, sw_mat);
	// Desactivar transpar?ncia
	glDisable(GL_BLEND);
};

void Alas(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	// Matrius Transformaci?
	glm::mat4 TransMatrix(1.0), ModelMatrix(1.0);
	//glm::mat4 NormalMatrix(1.0);
	CColor col_object;

	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 1.0;	col_object.g = 1.0;		col_object.b = 1.0;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);

	draw_TriEBO_Object(GLU_DISK); //int nvertD = gluDisk_VAO(0.0f, 5.0f, 6, 1);

	// Ala 1 Parte central
	//Parte Exterior
		//glPushMatrix();
		  //glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 1.0;	col_object.g = 1.0;		col_object.b = 1.0;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslatef(25.25f, 0.0f, 0.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	//glScaled(10.0f, 10.0f, 5.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(25.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_CYLINDER);	//gluCylinder(5.0f, 5.0f, 0.5f, 6, 1);
	//glPopMatrix();

	//Tapas
	//glPushMatrix();
//	  glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	  //glTranslatef(25.25f, 0.0f, 0.0f);
	  //glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScaled(10.0f, 10.0f, 5.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(25.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

	//glPushMatrix();
//	  glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	  //glTranslatef(27.75f, 0.0f, 0.0f);
	  //glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScaled(10.0f, 10.0f, 5.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(27.75f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

//Parte Interior
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	SetColor4d(0.0, 0.0, 0.0, 1.0);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.0;	col_object.g = 0.0;		col_object.b = 0.0;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslated(25.25f, 0.0f, 0.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	//glScaled(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(25.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER1); // gluCylinder(5.0f, 5.0f, 2.0f, 6, 1);
	//glPopMatrix();

//Tapas
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //glTranslatef(25.25f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(25.75f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);

	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //glTranslatef(29.25f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(29.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

//Decoracion Exterior
	int j;
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //glTranslatef(26.5f, 0.0f, 0.0f);
	  //glScalef(15.75f, 13.75f, 13.75f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glRotatef(30.0f, 0.0f, 0.0f, 1.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(26.5f, 0.0f, 0.0f));
	TransMatrix = glm::scale(TransMatrix, vec3(15.75f, 13.75f, 13.75f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(30.f), vec3(0.0f, 0.0f, 1.0f));
	for (j = 0; j < 3; j = j + 1)
	{	//glRotatef(60, 0, 0, 1);
		TransMatrix = glm::rotate(TransMatrix, radians(60.f), vec3(0.0f, 0.0f, 1.0f));
		//glPushMatrix();
		   //glScalef(12.7f * 0.583f, 0.1f, 0.3f);
		ModelMatrix = glm::scale(TransMatrix, vec3(12.7f * 0.583f, 0.1f, 0.3f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE); //glutSolidCube(1.0f);
		//glPopMatrix();
	}
	//glPopMatrix();

	int u;
	//glPushMatrix();
	//glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	TransMatrix = MatriuTG;
	for (u = 0; u < 6; u = u + 1)
	{	//glRotated(60, 1.0, 0.0, 0.0);
		TransMatrix = glm::rotate(TransMatrix, radians(60.f), vec3(1.0f, 0.0f, 0.0f));
		//glPushMatrix();
			//glTranslatef(26.5f, 0.0f, 43.25f);
			//glRotatef(90, 0.0, 0.0, 1.0);
			//glScalef(10 * 5.155f, 5.0f, 3.0f);
		ModelMatrix = glm::translate(TransMatrix, vec3(26.5f, 0.0f, 43.25f));
		ModelMatrix = glm::rotate(ModelMatrix, radians(90.f), vec3(0.0f, 0.0f, 1.0f));
		ModelMatrix = glm::scale(ModelMatrix, vec3(10 * 5.155f, 5.0f, 3.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE); //glutSolidCube(1.0f);
		//glPopMatrix();
	}
	//glPopMatrix();


//Ala 2 Parte central 
//Parte Exterior
	//glPushMatrix();
	  //glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	SetColor4d(1.0, 1.0, 1.0, 1.0);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 1.0;	col_object.g = 1.0;		col_object.b = 1.0;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslated(-27.75f, 0.0f, 0.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	//glScaled(10.0, 10.0, 5.0);
	TransMatrix = glm::translate(MatriuTG, vec3(-27.75f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_CYLINDER); //gluCylinder(5.0f, 5.0f, 0.5f, 6, 1);
	//glPopMatrix();

//Tapas
	//glPushMatrix();
	  //glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	  //glTranslatef(-27.75f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(10.0f, 10.0f, 5.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-27.75f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

	//glPushMatrix();
	  //glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	  //glTranslatef(-25.25f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(10.0f, 10.0f, 5.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-25.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(10.0f, 10.0f, 5.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

//Parte Interior
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  // Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.0;	col_object.g = 0.0;		col_object.b = 0.0;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslatef(-29.25f, 0.0f, 0.0f);
	//glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	//glScalef(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-29.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER1); // gluCylinder(5.0f, 5.0f, 2.0f, 6, 1);
	//glPopMatrix();

//Tapas
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //glTranslatef(-29.25f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-29.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //SetColor4d(0.0, 0.0, 0.0, 0.0);
	  //glTranslatef(-25.25f, 0.0f, 0.0f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glScalef(2.0f, 2.0f, 2.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-25.25f, 0.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_DISK);	//gluDisk(0.0f, 5.0f, 6, 1);
	//glPopMatrix();

//Decoracion Exterior
	int w;
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //SetColor4d(0.0, 0.0, 0.0, 0.0);
	  //glTranslatef(-26.5f, 0.0f, 0.0f);
	  //glScalef(15.75f, 13.75f, 13.75f);
	  //glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
	  //glRotatef(30.0f, 0.0f, 0.0f, 1.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(-26.5f, 0.0f, 0.0f));
	TransMatrix = glm::scale(TransMatrix, vec3(15.75f, 13.75f, 13.75f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(30.f), vec3(0.0f, 0.0f, 1.0f));
	for (w = 0; w < 3; w = w + 1)
	{	//glRotatef(60.0f, 0.0f, 0.0f, 1.0f);
		TransMatrix = glm::rotate(TransMatrix, radians(60.f), vec3(0.0f, 0.0f, 1.0f));
		//glPushMatrix();
			//glScalef(12.7f * 0.583f, 0.1f, 0.3f);
		ModelMatrix = glm::scale(TransMatrix, vec3(12.7f * 0.583f, 0.1f, 0.3f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE); //glutSolidCube(1.0f);
		//glPopMatrix();
	}
	//glPopMatrix();

	int h;
	//glPushMatrix();
	  //glColor4f(0.0f, 0.0f, 0.0f, 0.0f);
	  //SetColor4d(0.0, 0.0, 0.0, 0.0);
	TransMatrix = MatriuTG;
	for (h = 0; h < 6; h = h + 1)
	{	//glRotated(60, 1.0, 0.0, 0.0);
		TransMatrix = glm::rotate(TransMatrix, radians(60.f), vec3(1.0f, 0.0f, 0.0f));
		//glPushMatrix();
			//glTranslatef(-26.5f, 0.0f, 43.25f);
			//glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
			//glScalef(10 * 5.155f, 5.0f, 3.0f);
		ModelMatrix = glm::translate(TransMatrix, vec3(-26.5f, 0.0f, 43.25f));
		ModelMatrix = glm::rotate(ModelMatrix, radians(90.f), vec3(0.0f, 0.0f, 1.0f));
		ModelMatrix = glm::scale(ModelMatrix, vec3(10 * 5.155f, 5.0f, 3.0f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE); //glutSolidCube(1.0f);
		//glPopMatrix();
	}
	//glPopMatrix();
	  //deleteVAO(GLU_DISK);
};


void Motor(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	// Matrius  
	glm::mat4 TransMatrix(1.0), ModelMatrix(1.0);
	//glm:: mat4 NormalMatrix(1.0);
	CColor col_object;

	//Helices Motor
	int j;
	//glPushMatrix();
	  //glColor4f(0.58f, 0.58f, 0.58f, 0.0f);
// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.58;	col_object.g = 0.58;	col_object.b = 0.58;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslatef(0.0f, -18.0f, 0.0f);
	//glRotated(-90.0f, 0.0f, 0.0f, 1.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	//glRotatef(45, 0, 0, 1);
	TransMatrix = glm::translate(MatriuTG, vec3(0.0f, -18.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(0.0f, 0.0f, 1.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(45.f), vec3(0.0f, 0.0f, 1.0f));
	for (j = 0; j < 6; j = j + 1)
	{	//glRotatef(30, 0, 0, 1);
		TransMatrix = glm::rotate(TransMatrix, radians(30.f), vec3(0.0f, 0.0f, 1.0f));
		//glPushMatrix();
		//glScalef(12 * 0.583f, 0.1f, 0.3f);
		ModelMatrix = glm::scale(TransMatrix, vec3(12 * 0.583f, 0.1f, 0.3f));
		// Pas ModelView Matrix a shader
		glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
		draw_TriEBO_Object(GLUT_CUBE); //glutSolidCube(1.0f);
		//glPopMatrix();
	}
	//glPopMatrix();

//Soporte Motor
	//glPushMatrix();
	//glColor4f(0.28f, 0.28f, 0.28f, 0.0f);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.28;	col_object.g = 0.28;	col_object.b = 0.28;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslatef(0.0f, -18.0f, 0.0f);
	//glRotated(-90.0f, 0.0f, 0.0f, 1.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	TransMatrix = glm::translate(MatriuTG, vec3(0.0f, -18.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(0.0f, 0.0f, 1.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_TORUS); //glutSolidTorus(1.0, 5.0, 20, 20);
	//glPopMatrix();
};

void Canon(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	// Matrius Transformaci?
	glm::mat4 TransMatrix(1.0), ModelMatrix(1.0);
	//glm:: mat4 NormalMatrix(1.0);
	CColor col_object;

	//Ca?ones

	// Salida ca?on 1
		//glPushMatrix();
			//glColor4d(0.28, 0.28, 0.28, 0.0);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.28;	col_object.g = 0.28;	col_object.b = 0.28;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslated(5.0, 8.0, -10.0);
	//glRotated(-90.0, 1.0, 0.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(5.0f, 8.0f, -10.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(1.0f, 0.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER2); //gluCylinder(1.0f, 0.5f, 5.0f, 60, 1);
	//glPopMatrix();

// Salida ca?on 2
	//glPushMatrix();
	//glColor4d(0.28, 0.28, 0.28, 0.0);
	//glTranslated(-5.0, 8.0, -10.0);
	//glRotated(-90.0, 1.0, 0.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(-5.0f, 8.0f, -10.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(1.0f, 0.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER2); // gluCylinder(1.0f, 0.5f, 5.0f, 60, 1);
	//glPopMatrix();

// Ca?on 1
	//glPushMatrix();
		//glColor4d(0.58, 0.58, 0.58, 0.0);
// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.58;	col_object.g = 0.58;		col_object.b = 0.58;	 col_object.a = 1.0;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslated(5.0, 10.0, -10.0);
	//glRotated(-90.0, 1.0, 0.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(5.0f, 10.0f, -10.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(1.0f, 0.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER3); // gluCylinder(0.35f, 0.35f, 5.0f, 80, 1);
	//glPopMatrix();

//Ca?on 2
	//glPushMatrix();
	//glColor4d(0.58, 0.58, 0.58, 1.0);
	//glTranslated(-5.0, 10.0, -10.0);
	//glRotated(-90.0, 1.0, 0.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(-5.0f, 10.0f, -10.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(1.0f, 0.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER3); // gluCylinder(0.35f, 0.35f, 5.0f, 80, 1);
	//glPopMatrix();
}

void Cuerpo(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	// Matrius Transformaci?
	glm::mat4 TransMatrix(1.0), ModelMatrix(1.0);
	//glm::mat4 NormalMatrix(1.0);
	CColor col_object;

	//Sujeccion de las Alas

	//Lado2
		//glPushMatrix();
		//glColor4d(0.16, 0.16, 0.16, 1.0);
	// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 0.16;	col_object.g = 0.16;	col_object.b = 0.16;	 col_object.a = 0.5;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glRotated(-90.0, 0.0, 1.0, 0.0);
	//glRotated(90.0, 0.0, 0.0, 1.0);
	//glScaled(2.0, 2.0, 2.5);
	TransMatrix = glm::rotate(MatriuTG, radians(-90.f), vec3(0.0f, 1.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 0.0f, 1.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.5f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER4); // gluCylinder(4.0f, 2.0f, 10.25f, 40, 1);
	//glPopMatrix();

//X2
	//glPushMatrix();
	//glColor4d(0.16, 0.16, 0.16, 1.0);
	//glTranslated(-25.0, 0.0, 0.0);
	//glRotated(90.0, 0.0, 1.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(-25.0f, 0.0f, 0.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_TORUS); // glutSolidTorus(1.0, 5.0, 20, 20);
	//glPopMatrix();

//Lado 1
	//glPushMatrix();
	//glColor4f(0.16f, 0.16f, 0.16f, 1.0f);
	//SetColor4d(0.16, 0.16, 0.16, 1.0);
	//glRotated(90.0, 0.0, 1.0, 0.0);
	//glRotated(90.0, 0.0, 0.0, 1.0);
	//glScaled(2.0, 2.0, 2.5);
	TransMatrix = glm::rotate(MatriuTG, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 0.0f, 1.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(2.0f, 2.0f, 2.5f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER4); // gluCylinder(4.0f, 2.0f, 10.25f, 40, 1);
	//glPopMatrix();

//X1
	//glPushMatrix();
	//glColor4d(0.16, 0.16, 0.16, 1.0);
	//SetColor4d(0.16, 0.16, 0.16, 1.0);
	//glTranslated(25.25, 0.0, 0.0);
	//glRotated(90.0, 0.0, 1.0, 0.0);
	TransMatrix = glm::translate(MatriuTG, vec3(25.25f, 0.0f, 0.0f));
	ModelMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_TORUS); //glutSolidTorus(1.0, 5.0, 20, 20);
	//glPopMatrix();

//Cuerpo
	//glPushMatrix();
	//glColor4d(0.16, 0.16, 0.16, 1.0);
	//SetColor4d(0.16, 0.16, 0.16, 1.0);
	//glScaled(1.75f, 1.75f, 1.5f);
	ModelMatrix = glm::scale(MatriuTG, vec3(1.75f, 1.75f, 1.5f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLU_SPHERE); //gluSphere(10.0f, 80, 80);
	//glPopMatrix();
}

void Cabina(GLint shaderId, glm::mat4 MatriuTG, bool sw_mat[5])
{
	// Matrius Transformaci?
	glm::mat4 TransMatrix(1.0), ModelMatrix(1.0);
	//glm:: mat4 NormalMatrix(1.0);
	CColor col_object;

	// Tapa Cabina
		//glPushMatrix();
		//glColor4d(1.0, 0.058, 0.058, 0.5);
		// Definici? propietats de reflexi? (emissi?, ambient, difusa, especular) del material.
	col_object.r = 1.0;	col_object.g = 0.058;	col_object.b = 0.058;	 col_object.a = 0.5;
	SeleccionaColorMaterial(shaderId, col_object, sw_mat);
	//glTranslated(0.0, 19.45, 0.0);
	//glRotated(-90.0, 0.0, 0.0, 1.0);
	//glRotated(90.0, 0.0, 1.0, 0.0);
	//glScaled(1.75, 1.75, 1.75);
	TransMatrix = glm::translate(MatriuTG, vec3(0.0f, 19.45f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(0.0f, 0.0f, 1.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(1.75f, 1.75f, 1.75f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER6); //gluDisk(0.0f, 1.5f, 8, 1);
	//glPopMatrix();

// Cristal Cabina
	//glPushMatrix();
	//glColor4d(1.0, 0.058, 0.058, 0.5);
	//glTranslated(0.0f, 19.45f, 0.0f);
	//glRotated(-90.0f, 0.0f, 0.0f, 1.0f);
	//glRotated(90.0f, 0.0f, 1.0f, 0.0f);
	//glScaled(1.75f, 1.75f, 1.75f);
	TransMatrix = glm::translate(MatriuTG, vec3(0.0f, 19.45f, 0.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(-90.f), vec3(0.0f, 0.0f, 1.0f));
	TransMatrix = glm::rotate(TransMatrix, radians(90.f), vec3(0.0f, 1.0f, 0.0f));
	ModelMatrix = glm::scale(TransMatrix, vec3(1.75f, 1.75f, 1.75f));
	// Pas ModelView Matrix a shader
	glUniformMatrix4fv(glGetUniformLocation(shaderId, "modelMatrix"), 1, GL_FALSE, &ModelMatrix[0][0]);
	draw_TriEBO_Object(GLUT_USER5); //gluCylinder(1.5f, 4.5f, 2.0f, 8, 1);
	//glPopMatrix();
}
// FI OBJECTE TIE: FETS PER ALUMNES -----------------------------------------------------------------