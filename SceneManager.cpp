///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();

	// initialize the texture collection
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;

	// destroy the created OpenGL textures
	DestroyGLTextures();
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/********************************************************
* DefineObjectMaterials()
* 
* this function defines the lighting properties of
* Various materials of objects used within the scene
********************************************************/
void SceneManager::DefineObjectMaterials()
{
	OBJECT_MATERIAL glassMaterial;
	glassMaterial.ambientColor = glm::vec3(0.4f, 0.4f, 0.4f);   // ambient light color value
	glassMaterial.ambientStrength = 0.3f;                       // ambient light strength value
	glassMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);   // diffuse color value
	glassMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);  // specular color value
	glassMaterial.shininess = 85.0;                             // specular strength

	glassMaterial.tag = "glass"; // tag as "glass"
	m_objectMaterials.push_back(glassMaterial); // store "glass"OBJECT_MATERIAL glassMaterial;

	OBJECT_MATERIAL aluminumMaterial;
	aluminumMaterial.ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);   // ambient light color value
	aluminumMaterial.ambientStrength = 0.4f;                       // ambient light strength value
	aluminumMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.2f);   // diffuse color value
	aluminumMaterial.specularColor = glm::vec3(0.6f, 0.5f, 0.4f);  // specular color value
	aluminumMaterial.shininess = 22.0;                             // specular strength

	aluminumMaterial.tag = "aluminum"; // tag as "aluminum"
	m_objectMaterials.push_back(aluminumMaterial); // store "aluminum"

	OBJECT_MATERIAL woodMaterial;
	woodMaterial.ambientColor = glm::vec3(0.4f, 0.3f, 0.1f);   // ambient light color value
	woodMaterial.ambientStrength = 0.2f;                       // ambient light strength value
	woodMaterial.diffuseColor = glm::vec3(0.3f, 0.2f, 0.1f);   // diffuse color value
	woodMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);  // specular color value
	woodMaterial.shininess = 0.3 ;                             // specular strength

	woodMaterial.tag = "wood"; // tag as "wood"
	m_objectMaterials.push_back(woodMaterial); // store "wood"

	OBJECT_MATERIAL paperMaterial;
	paperMaterial.ambientColor = glm::vec3(0.4f, 0.4f, 0.4f);   // ambient light color value
	paperMaterial.ambientStrength = 0.2f;                       // ambient light strength value
	paperMaterial.diffuseColor = glm::vec3(0.3f, 0.2f, 0.1f);   // diffuse color value
	paperMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);  // specular color value
	paperMaterial.shininess = 0.3;                             // specular strength

	paperMaterial.tag = "paper"; // tag as "paper"
	m_objectMaterials.push_back(paperMaterial); // store "paper"

	OBJECT_MATERIAL bindingMaterial;
	bindingMaterial.ambientColor = glm::vec3(0.3f, 0.3f, 0.3f);  //ambient light color value
	bindingMaterial.ambientStrength = 0.01f;                       // ambient light strength value
	bindingMaterial.diffuseColor = glm::vec3(0.25f, 0.25f, 0.25f);   // diffuse color value
	bindingMaterial.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);  // specular color value
	bindingMaterial.shininess = 0.0f;                             // specular strength

	bindingMaterial.tag = "binding"; // tag as "binding"
	m_objectMaterials.push_back(bindingMaterial); // store "binding"



}

/***********************************************************
  *  LoadSceneTextures()
  *
  *  This method is used for preparing the 3D scene by loading
  *  the shapes, textures in memory to support the 3D scene
  *  rendering
  ***********************************************************/
void SceneManager::LoadSceneTextures()
{
	bool bReturn = false;

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/pavers.jpg", // file location of the .jpg for texture
		"floor"); // texture id set to floor

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/download.png", // file location of the .jpg for texture
		"coke"); // texture id set to coke
	// coca-cola is a registered trademark to which I have no affiliation 
	
	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/pencil_tip.jpg", // file location of the .jpg for texture
		"pencilTip"); // texture id set to pencilTip

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/stainless.jpg", // file location of the .jpg for texture
		"stainless"); // texture id set to stainless

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/notebook-page.jpg", // file location of the .jpg for texture
		"notebook"); // texture id set to notebook

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/knife_handle.jpg", // file location of the .jpg for texture
		"woodtable"); // texture id set to woodtable

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/eraser.jpg", // file location of the .jpg for texture
		"eraser"); // texture id set to eraser

	// create the next texture unit 
	bReturn = CreateGLTexture(
		"../../Utilities/textures/awesomeface.png", // file location of the .png for texture
		"face"); // texture id set to face

	
	
	BindGLTextures();
}

/**************************************************************/
/* SetupSceneLights()
* 
* This method configures the light sources for the scene 
***************************************************************/

void SceneManager::SetupSceneLights()
{
	// set window light 1 properties lightSources index 0
	m_pShaderManager->setVec3Value("lightSources[0].position", -5.0f, 7.0f, 1000.0f); // position
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.2f, 0.2f, 0.2f); // ambient color 
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", .01f, .01f, 0.01f); // diffuse color
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", .01f, .01f, .01f); // specular color
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 2.0); // focal strenth
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.05f); // specular intensity

	// set window light 2 properties lightSources index 1
	m_pShaderManager->setVec3Value("lightSources[1].position", 5.0f, 7.0f, 1000.0f); // position
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.2f, 0.2f, 0.2f); // ambient color 
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", .01f, .01f, 0.01f); // diffuse color
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", .01f, .01f, .01f); // specular color
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 2.0f); // focal strenth
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.05f); // specular intensity
	
	// set ceiling light 3 properties lightSources index 2
	m_pShaderManager->setVec3Value("lightSources[2].position", -5.0f, 50.0f, -15.0f); // position
	m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.01f, 0.01f, 0.01f); // ambient color 
	m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", .7f, 0.7f, 0.7f); // diffuse color
	m_pShaderManager->setVec3Value("lightSources[2].specularColor", .5f, .5f, .5f); // specular color
	m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 16.0f); // focal strenth
	m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.01f); // specular intensity

	// set ceiling light 4 properties lightSources index 3
	m_pShaderManager->setVec3Value("lightSources[3].position", 5.0f, 50.0f, -15.0f); // position
	m_pShaderManager->setVec3Value("lightSources[3].ambientColor", 0.01f, 0.01f, 0.01f); // ambient color 
	m_pShaderManager->setVec3Value("lightSources[3].diffuseColor", .7f, 0.7f, 0.7f); // diffuse color
	m_pShaderManager->setVec3Value("lightSources[3].specularColor", .5f, .5f, .5f); // specular color
	m_pShaderManager->setFloatValue("lightSources[3].focalStrength", 16.0f); // focal strenth
	m_pShaderManager->setFloatValue("lightSources[3].specularIntensity", 0.01f); // specular intensity
	
	

	m_pShaderManager->setBoolValue("bUseLighting", true);
}


/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	LoadSceneTextures(); // call the load scene textures function
	DefineObjectMaterials(); // call the function to define object materials
	SetupSceneLights(); // call the function to set up the scene lighting
	
	
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	/* load in basic shape meshes */
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadTorusMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
	m_basicMeshes->LoadPrismMesh();
	m_basicMeshes->LoadPyramid3Mesh();
	m_basicMeshes->LoadPyramid4Mesh();
	m_basicMeshes->LoadSphereMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(30.0f, 1.0f, 20.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("woodtable");
	SetShaderMaterial("wood");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/

	/** draw the notebook **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(10.0f, .5f, 10.0f); // set scale to 10x in x and z axis and .5 in y to make it short

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f; 
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.25f, 2.0f);
	// model at (-5.5,.25,2) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, 1, 1, 1); // white shader for now
	SetShaderTexture("notebook"); // set shader to notebook
	SetShaderMaterial("paper");


	
	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	/******************************************/



	/** draw pencil body **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(.1f, 4.50f, .1f); 
	//scale .1 x 4.5 y .1 z to get a long skinny cylinder

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees in x direction to lay it down
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.6f, 1.5f);
	// set position to (-5.5, 0.6, 1.5) to get it on top of notebook

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, .5, .2, 1); // color orange
	SetShaderMaterial("wood");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/***********************************************/

	/** draw pencil body **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(.1f, 4.5f, .1f);
	//scale .1 x 4.5 y .1 z to get a long skinny cylinder
	// 
	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees in x direction to lay it down
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.5f, 0.6f, 1.5f);
	// set position to (-6.5, .6, 1.5) to get it on top of notebook

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, .5, .2, 1);
	// color orange
	SetShaderMaterial("wood");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/******************************************/

	/** draw pencil tip **/
	
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .5f, 0.1f); // scaled to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate to match orientation of pencil body
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.5f, 0.6f, 6.0f);
	// position at (-6.5, 1, 6.0) to align with pencil body

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.89, 0.839, 0.667, 1);// color brown
	SetShaderTexture("pencilTip"); // set shader to texture pencilTip
	SetShaderMaterial("wood");
	

	// draw the mesh with transformation values
	m_basicMeshes->DrawConeMesh();
	/********************************************/

	/** draw pencil tip **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .5f, 0.1f); 
	// scale to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate to match pencil body orientation
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.6f, 6.0f);
	// position at (-5.5, .6, 6.0) to align with pencil body

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.89, 0.839, 0.667, 1);// color  light brown
	SetShaderTexture("pencilTip"); // set shader to texture pencilTip
	SetShaderMaterial("wood");

	// draw the mesh with transformation values
	m_basicMeshes->DrawConeMesh();
	/************************************************/

	
	/** draw pencil lead tip **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.08f, .52f, 0.08f); // scaled to match pencil tip

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate to match orientation of pencil tip
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.5f, 0.6f, 6.0f);
	// position at (-6.5, 1, 6.0) to align with pencil tip

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.01f, 0.01f, 0.01f, 1);// color black
	SetShaderMaterial("wood");


	// draw the mesh with transformation values
	m_basicMeshes->DrawConeMesh();
	/********************************************/
	
	/** draw pencil lead tip **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.08f, .52f, 0.08f); // scaled to match pencil tip

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate to match orientation of pencil tip
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.6f, 6.0f);
	// position at (-6.5, 1, 6.0) to align with pencil tip

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.01f, 0.01f, 0.01f, 1);// color black
	SetShaderMaterial("wood");


	// draw the mesh with transformation values
	m_basicMeshes->DrawConeMesh();
	/********************************************/

	/**draw pencil eraser**/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .2f, 0.1f);
	// scale to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees to align with pencil body
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.6f, 0.8);
	// position at (-5.5, 0.6, 0.6) to align with pencil

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, .6, .6, 1);
	// color pink

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	/************************************************/

	/**draw pencil eraser**/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .2f, 0.1f);
	// scale to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees to align with pencil body
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.5f, 0.6f, 0.8f);
	// position at (-6.5, 0.6, 0.6) to align with pencil

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, .6, .6, 1);
	// color pink

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	/************************************************/

	/**draw pencil eraser metal **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .5f, 0.1f);
	// scale to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees to align with pencil body
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-6.5f, 0.6f, 1.0f);
	// position at (-6.5, 1, 1.0) to align with pencil

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(.553, .553, .553, 1);
	// color silver
	SetShaderMaterial("aluminum");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	/************************************************/

	/**draw pencil eraser metal **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.1f, .5f, 0.1f);
	// scale to match pencil body

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f; // rotate 90 degrees to align with pencil body
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-5.5f, 0.6f, 1.0f);
	// position at (-5.5, 1, 1.0) to align with pencil
	// 
	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(.553, .553, .553, 1);
	// color silver
	SetShaderMaterial("aluminum");

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	/************************************************/

	
	/****    Draw Notebook Bindings      ********************
	* Add notebook bindings using a for loop to iterate 
	* through range on z axis with a for loop where i ranges
	* from 6.9 to -2.9 and i increments by -.3 
	********************************************************/
	for (double i = 6.9; i >= -2.9; i -= .3) {

		// set the XYZ scale for the mesh
		scaleXYZ = glm::vec3(0.25f, 0.35f, 0.25f); // set to appropriate scale for notebook bindings

		// set the XYZ rotation for the mesh
		XrotationDegrees = 15.0f; // slight rotation to look accurate
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		// set the XYZ position for the mesh
		positionXYZ = glm::vec3(-0.5f, .3f, i); // z value uses variable i

		// set the transformations into memory to be used on the drawn meshes
		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		// set the color values into the shader
		SetShaderColor(.053, .053, .053, 1);// color silver
		SetShaderTexture("stainless");
		// fix me add stainless steel material
		SetShaderMaterial("binding");
		

		// draw the mesh with transformation values
		m_basicMeshes->DrawTorusMesh();
		/************************************************/
	}
		/** draw soda can bottom **/

		// set the XYZ scale for the mesh
		scaleXYZ = glm::vec3(1.5, .3f, 1.5f); // base scale of 1

		// set the XYZ rotation for the mesh
		XrotationDegrees = 180.0f; // flip 180 degrees
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		// set the XYZ position for the mesh
		positionXYZ = glm::vec3(-4.5f, .3f, -7.0f);
		// position at (-4.5, .3, -7)

		// set the transformations into memory to be used on the drawn meshes
		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		// set the color values into the shader
		SetShaderColor(.253, .253, .253, 1);
		// color silver
		SetShaderMaterial("aluminum");

		// draw the mesh with transformation values
		m_basicMeshes->DrawTaperedCylinderMesh();
	
	/************************************************/


	/** draw soda can body **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.5, 4.0f, 1.5f); // base scale of 1

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-4.5f, 0.3f, -7.0f);
	// position at (-4.5, 0.3, -7)

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(.5, 0, 0, 1);// color silver
	SetShaderTexture("coke");
	SetShaderMaterial("aluminum");	

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();
	/************************************************/

	/** draw soda can top **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.5, 0.3f, 1.5f); // base scale of 1

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f; 
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-4.5f, 4.3f, -7.0f);
	// position at (-4.5, 4.2, -7)

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(.253, .253, .253, 1); // color silver
	SetShaderMaterial("aluminum");

	// draw the mesh with transformation values
	m_basicMeshes->DrawTaperedCylinderMesh();
	/************************************************/

	/**draw eraser paper **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.0f, .5f, 1.5f);
	// scale to eraser sizes

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f; 
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-3.5f, 0.7f, 1.0f);
	// position at (-3.5, 0.7, 1.0) to place on notebook
	// 
	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0, 0, .7, 1);
	// color blue

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	/************************************************/

	/**draw eraser body **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.0f, .5f, 0.5f);
	// scale to eraser sizes

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-2.5f, 0.7f, 1.0f);
	// position at (-2.5, 0.7, 1) to place on notebook
	// 
	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0, 0, 0, 1);// color black
	SetShaderTexture("eraser");
	

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	/************************************************/

	/** draw the laptop base **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(10.0f, .5f, 9.0f); // set scale to 10x in x and 9x in z axis and .5 in y axis

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 135.0f; // rotate 135 degrees
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(8.5f, 0.25f, 2.0f);
	// model at (8.5,.25,2) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.1, 0.1, 0.1, 1); // black shader for now
	//fixme set shader to laptop 

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	/******************************************/

	/** draw the laptop top **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(9.0f, .25f, 10.0f); // set scale to 9x in x and 10x in z axis and .5 in y axis
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f; 
	YrotationDegrees = 45.0f; // rotate 45 degrees
	ZrotationDegrees = 80.0f; // rotate 80 degrees

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.25f, 4.75f, -1.75f);
	// model at (12.25, 4.75, -1.75) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0.1, 0.1, 0.1, 1); // grey shader for now
	//fixme set shader to laptop 

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();
	/******************************************/

	/** draw the laptop top screen **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(4.0f, .25f, 4.5f); // set scale to 4x in x and 4.5x in z axis and .25 in y axis
	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 45.0f; // rotate 45 degrees
	ZrotationDegrees = 80.0f; // rotate 80 degrees

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(12.25f, 4.75f, -1.55f);
	// model at (12.25, 4.75, -1.55) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(1, 1, 1, 1); // white shader for now
	// set shader to laptop 
	SetShaderTexture("face");
	SetShaderMaterial("glass");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/******************************************/

	/** draw the laptop keyboard plane **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(4.0f, .25f, 3.0f); // set scale to 4x in x and 3x in z axis and .25 in y axis

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 135.0f; // rotate 135 degrees
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(9.4f, .55f, 1.1f);
	// model at (9.4,.55, 1.1) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0, 0, 0, 1); // black shader for now
	
	
	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/******************************************/

	/** draw the laptop trackpad plane **/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.0f, .25f, .75f); // set scale to 1x in x and .75x in z axis and .25 in y axis

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 135.0f; // rotate 135 degrees
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(6.0f, .55f, 4.5f);
	// model at (6.0,.55,4.5) coordinates

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the color values into the shader
	SetShaderColor(0, 0, 0, 1); // black shader for now
	

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/******************************************/

}
