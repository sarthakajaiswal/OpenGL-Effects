/*
	TODO: bright colors for pyramid also 
*/

// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h> 

// Custom heander files
#include "OGL.h"
#include "Sphere.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

// used for Matrix and Transformation related mathematics 
// in vulkan, glm library is used for this purpose. | glm-> graphics library mathematics 
#include "vmath.h"  // v -> vermilion | framework used by RedBook" 
using namespace vmath; 

#define STB_IMAGE_IMPLEMENTATION 
#include "stb_image.h"

// ImGui related 
#include "ImGui/imgui.h" 
#include "ImGui/imgui_impl_win32.h" 
#include "ImGui/imgui_impl_opengl3.h" 
#include "ImGui/imgui_impl_dx11.h" 

// callback function 
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM); 

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 
#pragma comment(lib, "Sphere.lib")

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

#define SCENE_FBO_WIDTH  800 
#define SCENE_FBO_HEIGHT  600

int BLUR_FBO_WIDTH = 128; 
int BLUR_FBO_HEIGHT = 128; 

// this variable stores window height and width at any given moment 
int winWidth = 0; 
int winHeight = 0; 

// global function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// global variable declarations
BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwstyle;
WINDOWPLACEMENT wpPrev;

//OpenGL related variables
HDC ghdc = NULL; 
HGLRC ghrc = NULL; 

// shader related variables 
GLuint shaderProgramObjectPerFragmentLight; // lighting 
GLuint lightSourceObjectShaderProgram = 0; 	// light source object
GLuint fullScreenTextureProgram = 0; // full-screen texture 
GLuint blendTexturesProgram = 0; // blending textures (used for originalSceneTexture + blurTexture)

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_COLOR, 
	AMC_ATTRIBUTE_TEXCOORD,  
	AMC_ATTRIBUTE_ELEMENT
}; 

// sphere 
GLuint vao_sphere = 0; 
GLuint vbo_position_sphere = 0; 
GLuint vbo_normal_sphere = 0; 
GLuint vbo_element_sphere = 0; 

// cube related variables 
GLuint vao_cube = 0;  
GLuint vbo_position_cube = 0; 
GLuint vbo_texCoord_cube = 0; 
GLuint vbo_normal_cube = 0; 

// full-screen quad related 
GLuint vao_fullscreen_quad = 0; 
GLuint vbo_position_fullscreen_quad = 0; 
GLuint vbo_texCoord_fullscreen_quad = 0; 

// pyramid related variables 
GLuint vao_pyramid = 0; 
GLuint vbo_position_position = 0; 
GLuint vbo_normal_position = 0; 

// per-vertex light program related uniforms 
GLuint modelMatrixUniform = 0; 
GLuint viewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 
GLuint laUniform[2]; 
GLuint ldUniform[2]; 
GLuint lsUniform[2]; 
GLuint lightPositionUniform[2]; 
GLuint kaUniform = 0; 
GLuint kdUniform = 0; 
GLuint ksUniform = 0; 
GLuint materialShininessUniform = 0; 
GLuint lKeyPressUniform = 0; 

// light source object related uniforms 
GLuint lightSourceObjectMVPMatrixUniform = 0;

// full-screen texture program related uniforms 
GLuint fullscreenTextureSamplerUniform = 0; 

// blend-texture program related uniforms 
GLuint sceneTextureSampler_blendTextures = 0; 
GLuint blurTextureSampler_blurTextures = 0;
GLuint exposureUniform_blurTextures = 0;

// matrices 
mat4 translationMatrix; 
mat4 rotationMatrix;  
mat4 scaleMatrix; 
mat4 viewMatrix; 
mat4 modelMatrix; 
mat4 modelViewProjectionMatrix; 
mat4 perspectiveProjectionMatrix; // mat4 is in vmath.h | vmath::mat4 
mat4 perspectiveProjectionMatrix_fbo_scene; 

// -------------------------- blur related variables --------------------------
int blurPower = 1;  // higher the value stronger the blur 

// fbo related variables 
// scene textured passed to hblurProgram creates texture in fbo_texture_hBlur 
GLuint fbo_hBlur = 0; 
GLuint rbo_hBlur = 0; 
GLuint fbo_texture_hBlur = 0; 

// texture in fbo_texture_hBlur in then passed to fbo_vBlur which creates our final fbo_texture_vBlur  
GLuint fbo_vBlur = 0; 
GLuint rbo_vBlur = 0; 
GLuint fbo_texture_vBlur = 0; 

// horizontal blur related 
GLuint shaderProgramObject_hBlur = 0; 
GLuint targetWidthUniform_hBlur = 0; 
GLuint textureSamplerUniform_hBlur = 0; 

// vertical blur related 
GLuint shaderProgramObject_vBlur = 0; 
GLuint targetHeightUniform_vBlur = 0; 
GLuint textureSamplerUniform_vBlur = 0; 
// --------------------------------------------------------------------------------------

// ------------------ final rendering on screen related ------------------
float exposure = 1.0f; 
// -------------------------------------------------------------------------------

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// sphere related variables 
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];
int gNumElements, gNumVertices; 

// fbo related variables 
GLuint fbo_scene = 0;
GLuint rbo_scene = 0;  
GLuint fbo_textures[2]; 

// light related variables 
struct Light 
{
	vec4 ambient; 
	vec4 diffuse; 
	vec4 specular; 
	GLfloat position[4]; 
}; 

struct Light lights[2]; 
BOOL bLight = FALSE; 

GLfloat materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f}; 
GLfloat materialDiffuse[] = {0.5f, 0.2f, 0.7f, 1.0f}; 
GLfloat materialSpecular[] = {0.7f, 0.7f, 0.7f, 1.0f}; 
GLfloat materialShininess = 256.0f; 

// rotation variables 
GLfloat anglePyramid = 0.0f; 

// check textures 
struct Texture 
{
    unsigned int id; 
    int width; 
    int height; 
    int components; 
}; 
Texture texture_wall; 

// Entry-point function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevinstance, LPSTR lpszCmdLine, int iCmdShow)
{
	// Function declarations
	int initialize(void);
	void resize(int, int);

	void display(void);
	void displayImGui(void);
	void update(void);
	void uninitialize(void);

	void update_scene(void); // scene on fbo texture 

	// variable declarations
	WNDCLASSEX wndclass;
	HWND hwnd;
	MSG msg;
	TCHAR szAppName[] = TEXT("RTR6");
	BOOL bDone = FALSE;

	// code
	// Create Log file
	gpFile = fopen(gszLogFileName, "w");
	if (gpFile == NULL)
	{
		MessageBox(NULL, TEXT("Log file creation FAILED!!!"), TEXT("File I/O error"), MB_OK);
		exit(0);
	}
	else
	{
		fprintf(gpFile, "Programme Started Successfully!\n");
	}

	wndclass.cbSize = sizeof(WNDCLASSEX);
	wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC; 
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.lpfnWndProc = WndProc;
	wndclass.hInstance = hInstance;
	wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));
	wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.lpszClassName = szAppName;
	wndclass.lpszMenuName = NULL;
	wndclass.hIconSm = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));

	RegisterClassEx(&wndclass);

	hwnd = CreateWindowEx(WS_EX_APPWINDOW,
					szAppName,
					TEXT("Three Moving Lights on Steady Sphere"),
					WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE,
					GetSystemMetrics(SM_CXSCREEN)/2 - WIN_WIDTH/2,  // X co-ordintate of window
					GetSystemMetrics(SM_CYSCREEN)/2 - WIN_HEIGHT/2, // Y co-ordintate of window
					WIN_WIDTH,	 // Width of window
					WIN_HEIGHT,	 // Height of window
					NULL,
					NULL,
					hInstance,
					NULL
				);

	ghwnd = hwnd;

	// show window
	ShowWindow(hwnd, iCmdShow);

	// Paint background of window
	UpdateWindow(hwnd);

	// Initialize
	int result = initialize();
	if (result != 0)
	{
		fprintf(gpFile, "Initialize() FAILED! \n");
		DestroyWindow(hwnd);
		hwnd = NULL;
	}
	else
	{
		fprintf(gpFile, "Initialize() Completed Successfully.\n");
	}

	// Set this window as Foreground & Active window
	SetForegroundWindow(hwnd);
	SetFocus(hwnd);

	// Game Loop
	while (bDone == FALSE)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) 
		{
			if (msg.message == WM_QUIT)
			{
				bDone = TRUE;
			}
			else
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}
		else
		{
			if (gbActiveWindow == TRUE)
			{
				if (gbEscapeKeyIsPressed == TRUE)
				{
					bDone = TRUE;
				}

				// display imgui 
				displayImGui(); 

				// render
				display();

				// update
				update(); 

				// update fbo scene 
				update_scene(); 
			}
		}
	}

	// Uninitialize
	uninitialize();

	return ((int)msg.wParam);
}

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	// function declaration 
	void toggleFullScreen(void);
	void resize(int, int); 
	void uninitialize(void); 

	// code
	if (ImGui_ImplWin32_WndProcHandler(hwnd, iMsg, wParam, lParam))
	{
		return true;
	}

	switch (iMsg)
	{
	case WM_CREATE:
		ZeroMemory((void *)&wpPrev, sizeof(WINDOWPLACEMENT)); 
		wpPrev.length = sizeof(WINDOWPLACEMENT);			  

		break;

	case WM_SETFOCUS:
		gbActiveWindow = TRUE;
		break;

	case WM_KILLFOCUS:
		gbActiveWindow = FALSE;
		break;

	case WM_ERASEBKGND:	
		return(0);
	
	case WM_SIZE:
		resize(LOWORD(lParam), HIWORD(lParam));
		break;

	case WM_KEYDOWN:
		switch (wParam)
		{
		case VK_ESCAPE: 
			gbEscapeKeyIsPressed = TRUE;
			break;

		default:
			break;
		}
		break;

	case WM_CHAR:
		switch (wParam)
		{
		case 'F':
		case 'f':
			if (gbFullScreen == FALSE)
			{
				toggleFullScreen();
				gbFullScreen = TRUE;
			}
			else
			{
				toggleFullScreen();
				gbFullScreen = FALSE;
			}
			break;
		
		case 'L': 
		case 'l': 
			if(bLight == FALSE) 
			{
				bLight = TRUE; 
			}
			else 
			{
				bLight = FALSE; 
			}
			break;

		default:
			break;
		}
		break;

	case WM_CLOSE:
		uninitialize();
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	default:
		break;
	}
	return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}

void toggleFullScreen(void)
{
	// variable declarations
	MONITORINFO mi;

	// code
	if (gbFullScreen == FALSE)
	{
		dwstyle = GetWindowLong(ghwnd, GWL_STYLE);
		if (dwstyle & WS_OVERLAPPEDWINDOW)
		{
			ZeroMemory((void *)&mi, sizeof(MONITORINFO));
			mi.cbSize = sizeof(MONITORINFO);

			if (GetWindowPlacement(ghwnd, &wpPrev) && GetMonitorInfo(MonitorFromWindow(ghwnd, MONITORINFOF_PRIMARY), &mi))
			{
				SetWindowLong(ghwnd, GWL_STYLE, dwstyle & ~WS_OVERLAPPEDWINDOW); // '~' removes or negates value
				SetWindowPos(ghwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_FRAMECHANGED);
			}
		}

		// ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
	}
	else
	{
		SetWindowPlacement(ghwnd, &wpPrev);
		SetWindowLong(ghwnd, GWL_STYLE, dwstyle | WS_OVERLAPPED); // '|' adds style , '~' removes style
		SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		
		// ShowCursor(TRUE);
	}
}

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void resize_fbo_scene(int, int); 
	void printGLInfo(void); 
	void uninitialize(void); 
	int initializeImGui(void); 
	BOOL createDoubleBufferFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint fboTextures[2]); 
	BOOL initializeFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture); 

	int initLightingProgram(void); 
	int initLightSourceObjectProgram(void); 
	int initFullScreenTextureProgram(void); 
	void initHorizontalBlurProgram(void); 
	void initVerticalBlurProgram(void); 
	int initblendTexturesProgram(void); 
	int initCube(void); 
	int initSphere(void); 
	int initPyramid(void); 
	int initTexturedQuad(void); 

	// variable declarations
	PIXELFORMATDESCRIPTOR pfd;
	int iPixelFormatIndex = 0;
	GLenum glewResult; 

	// code
	// Pixel Format Descriptor initialisation
	ZeroMemory((void *)&pfd, sizeof(PIXELFORMATDESCRIPTOR));
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1; // FFP in Windows, expects this to be 1 by default
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cRedBits = 8;
	pfd.cGreenBits = 8;
	pfd.cBlueBits = 8;
	pfd.cAlphaBits = 8;
	pfd.cDepthBits = 32; 
	
	// getdc
	ghdc = GetDC(ghwnd);
	if (ghdc == NULL)
	{
		fprintf(gpFile, "GetDC() function FAILED! \n");
		return(-1);
	}

	// Get matching Pixel Format Index using hdc & pfd
	iPixelFormatIndex = ChoosePixelFormat(ghdc, &pfd);
	if (iPixelFormatIndex == 0)
	{
		fprintf(gpFile, "ChoosePixelFormat() FAILED! \n");
		return(-2);
	}

	// Select the Pixel Format of found index
	if (SetPixelFormat(ghdc, iPixelFormatIndex, &pfd) == FALSE)
	{
		fprintf(gpFile, "SetPixelFormat() FAILED! \n");
		return(-3);
	}

	// Create Rendering Context using hdc, pfd & iPixelFormatIndex
	ghrc = wglCreateContext(ghdc);
	if (ghrc == NULL)
	{
		fprintf(gpFile, "wglCreateContext() FAILED! \n");
		return(-4);
	}

	// Make this rendering context as current context
	if (wglMakeCurrent(ghdc, ghrc) == FALSE)
	{
		fprintf(gpFile, "wglMakeCurrent() FAILED! \n");
		return(-5);
	}
	
	// initialize glew 
	glewResult = glewInit(); 
	if(glewResult != GLEW_OK) 
	{
		fprintf(gpFile, "glewInit() failed\n"); 
		return (-6); 
	} 

	Texture loadTexture(const char* pathToImage, BOOL bFlipImage); 
	texture_wall = loadTexture("box_texture.png", FALSE); 

	// printGLInfo(); 

	// shader program initialization 
	assert(initLightingProgram() == 0); 
	assert(initLightSourceObjectProgram() == 0); 
	assert(initFullScreenTextureProgram() == 0); 

	initHorizontalBlurProgram(); 
	initVerticalBlurProgram(); 

	initblendTexturesProgram(); 

	// object initialization 
	assert(initCube() == 0); 
	assert(initSphere() == 0); 
	assert(initPyramid() == 0); 
	assert(initTexturedQuad() == 0);

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 
	
	// Instruct OpenGl to choose the colour to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// create FBO to render scene 
	createDoubleBufferFBO(SCENE_FBO_WIDTH, SCENE_FBO_HEIGHT, &fbo_scene, &rbo_scene, fbo_textures); 
	
	initializeFBO(BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT, &fbo_hBlur, &rbo_hBlur, &fbo_texture_hBlur); 
	initializeFBO(BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT, &fbo_vBlur, &rbo_vBlur, &fbo_texture_vBlur); 

	assert(initializeImGui() == 0); 

	perspectiveProjectionMatrix = mat4::identity(); /* analogous to glLoadIndentity() in FFP */

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
	resize_fbo_scene(SCENE_FBO_WIDTH, SCENE_FBO_HEIGHT); 
		
	// initialization of two lights 
	lights[0].ambient = vec4(0.0f, 0.0f, 0.0f, 1.0f); 
	lights[0].diffuse = vec4(0.5f, 0.0f, 0.0f, 1.0f); 
	lights[0].specular = vec4(1.0f, 0.0f, 0.0f, 1.0f); 
	lights[0].position[0] = -3.0f; 
	lights[0].position[1] = 1.20f; 
	lights[0].position[2] = 0.0f; 
	lights[0].position[3] = 1.0f; 
	lights[1].ambient = vec4(0.0f, 0.0f, 0.0f, 1.0f); 
	lights[1].diffuse = vec4(0.0f, 0.0f, 0.5f, 1.0f); 
	lights[1].specular = vec4(0.0f, 0.0f, 1.0f, 1.0f); 
	lights[1].position[0] = 3.0f; 
	lights[1].position[1] = 1.20f; 
	lights[1].position[2] = 0.0f; 
	lights[1].position[3] = 1.0f; 

	return (0);
}

Texture loadTexture(const char* pathToImage, BOOL bFlipImage) 
{
	// function prototypes 
	void uninitialize(void); 

	// variable declarations 
	Texture texture; 
	unsigned char* pData = NULL; 

	// code 
	if(bFlipImage == TRUE) 
	{
		stbi_set_flip_vertically_on_load(1); 
	} 

	// get the image data 
	pData = stbi_load(pathToImage, &texture.width, &texture.height, &texture.components, 0); 
	if(pData == NULL) 
	{
		fprintf(gpFile, "Texture loading failed for %s\n", pathToImage); 
		uninitialize(); 
		exit(EXIT_FAILURE); 
	}  	
	
	// generate OpenGL texture object 
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4); 	
	glGenTextures(1, &texture.id);
	glBindTexture(GL_TEXTURE_2D, texture.id); 

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);  
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	GLenum format; 
	switch(texture.components) 
	{
		case 1: 
			format = GL_R; 
			break; 

		case 2: 
			format = GL_RG; 
			break; 

		case 3: 
			format = GL_RGB; 
			break; 

		case 4: 
			format = GL_RGBA; 
			break; 

		default: 
			format = GL_RGBA; 
			break; 
	} 

	glTexImage2D(
		GL_TEXTURE_2D, 
		0, 
		format, 
		texture.width, 
		texture.height, 
		0, 
		format, 
		GL_UNSIGNED_BYTE, 
		pData
	);
	glGenerateMipmap(GL_TEXTURE_2D);  

	glBindTexture(GL_TEXTURE_2D, 0); 
	stbi_image_free(pData); 
	pData = NULL; 

	fprintf(gpFile, "Texture loaded : %s\n", pathToImage); 

	stbi_set_flip_vertically_on_load(0); 

	return (texture); 
}  

void printGLInfo(void) 
{
	// variable declarations 
	GLint numExtensions, i; 

	// code 
	fprintf(gpFile, "OpenGL Vendor = %s\n", glGetString(GL_VENDOR)); 
	fprintf(gpFile, "OpenGL Renderer = %s\n", glGetString(GL_RENDERER));  
	fprintf(gpFile, "OpenGL Version = %s\n", glGetString(GL_VERSION)); 

	fprintf(gpFile, "GLSL Version = %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION)); 

	// get number of extensions 
	glGetIntegerv(GL_NUM_EXTENSIONS, &numExtensions);  
	fprintf(gpFile, "Number of extensions = %d\n", numExtensions);  
	
	// print OpenGL extensions 
	for(i = 0; i < numExtensions; ++i) 
	{
		fprintf(gpFile, "%s\n", glGetStringi(GL_EXTENSIONS, i)); 
	} 
} 

int initLightingProgram(void) 
{
	void uninitialize(void); 
	
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCodePerFragmentLight = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" \
	
	"out vec3 out_transformedNormals;\n" \
	"out vec3 out_lightDirection[2];\n" \
	"out vec3 out_viewerVector;\n" \
	
	"uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \
	"uniform vec4 uLightPosition[2];\n" \
	"uniform int uLKeyIsPressed;\n" \
	
	"void main(void) \n" \
	"{\n" \
		"out_lightDirection[0] = vec3(1.0f, 1.0f, 1.0f); "	
		"out_lightDirection[1] = vec3(1.0f, 1.0f, 1.0f); "	

		"gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \

		"if(uLKeyIsPressed == 1)\n" \
		"{\n" \
			"vec4 eyeCoordinates = uViewMatrix * uModelMatrix * aPosition;\n" \
			"mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n" \
			
			"out_transformedNormals = normalMatrix * aNormal;\n" \
			"out_viewerVector = -eyeCoordinates.xyz;\n" \
			"out_lightDirection[0] = vec3(uLightPosition[0] - eyeCoordinates);\n" \
			"out_lightDirection[1] = vec3(uLightPosition[1] - eyeCoordinates);\n" \
		"}\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCodePerFragmentLight, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar *szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCodePerFragmentLight = 
	"#version 460 core\n" \
	
	"in vec3 out_transformedNormals;\n" \
	"in vec3 out_lightDirection[2];\n" \
	"in vec3 out_viewerVector;\n" \
	
	"uniform vec3 uLa[2];\n" \
	"uniform vec3 uLd[2];\n" \
	"uniform vec3 uLs[2];\n" \
	"uniform vec3 uKa;\n" \
	"uniform vec3 uKd;\n" \
	"uniform vec3 uKs;\n" \
	"uniform float uMaterialShininess;\n" \
	"uniform int uLKeyIsPressed;\n" \
	
	"layout (location=0) out vec4 FragColor;\n" \
	// "layout (location=1) out vec4 BrightColor;\n"  
	
	"void main(void)\n" \
	"{\n" \
		"vec3 phong_ADS_light = vec3(0.0f, 0.0f, 0.0f);\n" \
	
		"if(uLKeyIsPressed == 1)\n" \
		"{\n" \
			"vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n" \
			"vec3 normalizedViewerVector = normalize(out_viewerVector);\n" \

			"vec3 ambientLight[2];\n" \
			"vec3 diffuseLight[2];\n" \
			"vec3 specularLight[2];\n" \

			"for(int i = 0; i < 2; ++i)\n" \
			"{\n" \
				"vec3 normalizedLightDirection = normalize(out_lightDirection[i]);\n" \
				"vec3 reflectionVector = reflect(-normalizedLightDirection, normalizedTransformedNormals);\n" \

				"ambientLight[i] = uLa[i] * uKa;\n" \
				"diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection, normalizedTransformedNormals), 0.0);\n" \
				"specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector, normalizedViewerVector), 0.0), uMaterialShininess);\n" \
				
				"phong_ADS_light = phong_ADS_light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n" \
			"}\n" \
		"}\n" \
		"else\n" \
		"{\n" \
			"phong_ADS_light = vec3(1.0f, 1.0f, 1.0f);\n" \
		"}\n" \
	
		"FragColor = vec4(phong_ADS_light, 1.0f);\n" \

		// "float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.2722));\n" \
		// "if(brightness > 1.0)\n" \
		// "	BrightColor = vec4(FragColor.rgb, 1.0);\n" \
		// "else\n" \
		// "	BrightColor = vec4(vec3(0.0), 1.0);\n" \

	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCodePerFragmentLight, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	shaderProgramObjectPerFragmentLight = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObjectPerFragmentLight, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObjectPerFragmentLight, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObjectPerFragmentLight, AMC_ATTRIBUTE_NORMAL, "aNormal");

	glAttachShader(shaderProgramObjectPerFragmentLight, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObjectPerFragmentLight); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObjectPerFragmentLight, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObjectPerFragmentLight, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObjectPerFragmentLight, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	modelMatrixUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uModelMatrix"); 
	viewMatrixUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uProjectionMatrix"); 
	
	laUniform[0] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLa[0]"); 
	ldUniform[0] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLd[0]"); 
	lsUniform[0] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLs[0]");
	lightPositionUniform[0] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLightPosition[0]"); 

	laUniform[1] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLa[1]"); 
	ldUniform[1] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLd[1]"); 
	lsUniform[1] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLs[1]");
	lightPositionUniform[1] = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLightPosition[1]"); 

	kaUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uKa"); 
	kdUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uKd"); 
	ksUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uKs");
	materialShininessUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uMaterialShininess"); 

	lKeyPressUniform = glGetUniformLocation(shaderProgramObjectPerFragmentLight, "uLKeyIsPressed"); 

	return (0); 
}

int initLightSourceObjectProgram(void) 
{
	void uninitialize(void); 

	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \

	"in vec4 aPosition;\n" \
	"in vec4 aColor;\n" \
	
	"uniform mat4 uMVPMatrix;\n" \
	
	"out vec4 out_color;\n" \
	
	"void main(void) \n" \
	"{\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
	"out_color = aColor;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \
	
	"in vec4 out_color;\n" \
	
	"layout (location=0) out vec4 FragColor;\n" \
	"layout (location=1) out vec4 BrightColor;\n" \

	"void main(void)\n" \
	"{\n" \
	"	FragColor = out_color;\n" \

	"	float brightness = dot(FragColor.rgb, vec3(0.2126, 0.7152, 0.2722));\n" \
	"	if(brightness > 1.0)\n" \
	"		BrightColor = vec4(FragColor.rgb, 1.0);\n" \
	"	else\n" \
	"		BrightColor = vec4(vec3(0.0), 1.0);\n" \
	"}\n"; 

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	lightSourceObjectShaderProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(lightSourceObjectShaderProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(lightSourceObjectShaderProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(lightSourceObjectShaderProgram, AMC_ATTRIBUTE_COLOR, "aColor"); // address fixation 

	glAttachShader(lightSourceObjectShaderProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(lightSourceObjectShaderProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(lightSourceObjectShaderProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(lightSourceObjectShaderProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(lightSourceObjectShaderProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	lightSourceObjectMVPMatrixUniform = glGetUniformLocation(lightSourceObjectShaderProgram, "uMVPMatrix"); 

	return (0); 
}

int initFullScreenTextureProgram(void) 
{
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_TexCoord;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = aPosition;\n" \
	"out_TexCoord = aTexCoord;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initToneMappingProgram(): vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	"#version 460 core\n" \

	"in vec2 out_TexCoord;\n" \
	"uniform sampler2D uTextureSampler;\n" \
	
	"out vec4 FragColor;\n" \
	
	"void main(void)\n" \
	"{\n" \
	"	FragColor = texture(uTextureSampler, out_TexCoord);\n" \
	"}\n"; 	

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initToneMappingProgram(): Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	fullScreenTextureProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(fullScreenTextureProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(fullScreenTextureProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(fullScreenTextureProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(fullScreenTextureProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(fullScreenTextureProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(fullScreenTextureProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(fullScreenTextureProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(fullScreenTextureProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initToneMappingProgram(): shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	fullscreenTextureSamplerUniform = glGetUniformLocation(fullScreenTextureProgram, "uTextureSampler"); 

	return (0); 
} 

void initHorizontalBlurProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"uniform float uTargetWidth;\n" \
	
	"out vec2 out_blurTexCoords[11];\n" \
	
	"void main(void) \n" \
	"{\n" \
		"gl_Position = aPosition;\n" \

		"vec2 centerTexCoords = aPosition.xy * 0.5 + 0.5;\n" \

		"float pixelSize = 1.0 / 512.0;\n" \

		"for(int i = -5; i <= 5; ++i)\n" \
		"{\n" \
			"out_blurTexCoords[i+5] = centerTexCoords + vec2(pixelSize * i, 0.0);\n" \
		"}\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	// (4) 
	"#version 460 core\n" \
	
	"in vec2 out_blurTexCoords[11];\n" \
	
	"uniform sampler2D uTextureSampler;\n" \
	
	"out vec4 FragColor;" \
	
	"void main(void)\n" \
	"{\n" \
	"	FragColor = vec4(0.0);\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[5]) * 0.198596;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
	"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
	"}\n"; 	

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	shaderProgramObject_hBlur = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_hBlur, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_hBlur, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObject_hBlur, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObject_hBlur, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_hBlur); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_hBlur, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_hBlur, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_hBlur, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	targetWidthUniform_hBlur = glGetUniformLocation(shaderProgramObject_hBlur, "uTargetWidth"); 
	textureSamplerUniform_hBlur = glGetUniformLocation(shaderProgramObject_hBlur, "uTextureSampler"); 
} 

void initVerticalBlurProgram(void) 
{
	// function declarations 
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \

	"uniform float uTargetWidth;\n" \
	
	"out vec2 out_blurTexCoords[11];\n" \
	
	"void main(void) \n" \
	"{\n" \
	"	gl_Position = aPosition;\n" \

	"	vec2 centerTexCoords = aPosition.xy * 0.5 + 0.5;\n" \
	"	float pixelSize = 1.0 / 512.0;\n" \

	"	for(int i = -5; i <= 5; ++i)\n" \
	"	{\n" \
	"		out_blurTexCoords[i+5] = centerTexCoords + vec2(0.0, pixelSize * i);\n" \
	"	}\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
		"#version 460 core\n" \
		"in vec2 out_blurTexCoords[11];\n" \
		"uniform sampler2D uTextureSampler;\n" \
		"out vec4 FragColor;" \
		"void main(void)\n" \
		"{\n" \
		"	FragColor = vec4(0.0);\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[5]) * 0.198596;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[4]) * 0.175713;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[3]) * 0.121703;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[2]) * 0.065984;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[1]) * 0.028002;\n" \
		"	FragColor += texture(uTextureSampler, out_blurTexCoords[0]) * 0.0093;\n" \
		"}\n"; 	

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	shaderProgramObject_vBlur = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_vBlur, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_vBlur, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObject_vBlur, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(shaderProgramObject_vBlur, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_vBlur); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_vBlur, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_vBlur, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_vBlur, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	targetHeightUniform_vBlur = glGetUniformLocation(shaderProgramObject_vBlur, "uTargetHeight"); 
	textureSamplerUniform_vBlur = glGetUniformLocation(shaderProgramObject_vBlur, "uTextureSampler"); 
} 

int initblendTexturesProgram(void) 
{
	void uninitialize(void); 

	// code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_TexCoord;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = aPosition;\n" \
	"out_TexCoord = aTexCoord;\n" \
	"}\n"; 

	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 
	glCompileShader(vertexShaderObject); 

	GLint status = 0; 
	GLint infoLogLength = 0; 
	GLchar* szInfoLog = NULL; 
	glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initBlendTexturesProgram(): vertex shader compilation log = %s\n", szInfoLog);  
			
				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 
	
	// ======================= FRAGMENT SHADER =========================== 
	const char* fragmentShaderSourceCode = 
	// (4) 
	"#version 460 core\n" \

	"in vec2 out_TexCoord;\n" \

	"uniform sampler2D uSceneTextureSampler;\n" \
	"uniform sampler2D uBlurTextureSampler;\n" \
	"uniform float uExposure;\n" \

	"out vec4 FragColor;\n" \
	
	"void main(void)\n" \
	"{\n" \
	"	vec3 hdrColor = texture(uSceneTextureSampler, out_TexCoord).rgb;\n" \
	"	vec3 bloomColor = texture(uBlurTextureSampler, out_TexCoord).rgb;\n" \
	"	hdrColor += bloomColor;\n" \

	"	vec3 mapped = vec3(1.0) - exp(-hdrColor * uExposure);\n" \

	"	FragColor = vec4(mapped, 1.0f);\n" \
	"}\n"; 	

	GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER); 

	glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL); 
	glCompileShader(fragmentShaderObject); 

	status = 0; 
	infoLogLength = 0; 
	szInfoLog = NULL; 

	glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initBlendTexturesProgram(): Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	blendTexturesProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(blendTexturesProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(blendTexturesProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(blendTexturesProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(blendTexturesProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(blendTexturesProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(blendTexturesProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(blendTexturesProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(blendTexturesProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initBlendTexturesProgram(): shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	sceneTextureSampler_blendTextures = glGetUniformLocation(blendTexturesProgram, "uSceneTextureSampler"); 
	blurTextureSampler_blurTextures = glGetUniformLocation(blendTexturesProgram, "uBlurTextureSampler"); 
	exposureUniform_blurTextures = glGetUniformLocation(blendTexturesProgram, "uExposure"); 

	return (0); 
} 

int initSphere(void) 
{
	getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

	// vertex array object for arrays of vertex attributes 
	glGenVertexArrays(1, &vao_sphere); 
	glBindVertexArray(vao_sphere); 
	
	// position 
	glGenBuffers(1, &vbo_position_sphere);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position_sphere);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &vbo_normal_sphere);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_sphere);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &vbo_element_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element_sphere);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	glBindVertexArray(0); 

	return (0); 
}

int initCube(void) 
{
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat cube_position[] = {
		// front
		1.0f,  1.0f,  1.0f, // top-right of front
		-1.0f,  1.0f,  1.0f, // top-left of front
		-1.0f, -1.0f,  1.0f, // bottom-left of front
		1.0f, -1.0f,  1.0f, // bottom-right of front

		// right
		1.0f,  1.0f, -1.0f, // top-right of right
		1.0f,  1.0f,  1.0f, // top-left of right
		1.0f, -1.0f,  1.0f, // bottom-left of right
		1.0f, -1.0f, -1.0f, // bottom-right of right

		// back
		1.0f,  1.0f, -1.0f, // top-right of back
		-1.0f,  1.0f, -1.0f, // top-left of back
		-1.0f, -1.0f, -1.0f, // bottom-left of back
		1.0f, -1.0f, -1.0f, // bottom-right of back

		// left
		-1.0f,  1.0f,  1.0f, // top-right of left
		-1.0f,  1.0f, -1.0f, // top-left of left
		-1.0f, -1.0f, -1.0f, // bottom-left of left
		-1.0f, -1.0f,  1.0f, // bottom-right of left

		// top
		1.0f,  1.0f, -1.0f, // top-right of top
		-1.0f,  1.0f, -1.0f, // top-left of top
		-1.0f,  1.0f,  1.0f, // bottom-left of top
		1.0f,  1.0f,  1.0f, // bottom-right of top

		// bottom
		1.0f, -1.0f,  1.0f, // top-right of bottom
		-1.0f, -1.0f,  1.0f, // top-left of bottom
		-1.0f, -1.0f, -1.0f, // bottom-left of bottom
		1.0f, -1.0f, -1.0f, // bottom-right of bottom
	}; 

    const GLfloat cube_normal[] = {
		// front surface
		0.0f,  0.0f,  1.0f, // top-right of front
		0.0f,  0.0f,  1.0f, // top-left of front
		0.0f,  0.0f,  1.0f, // bottom-left of front
		0.0f,  0.0f,  1.0f, // bottom-right of front

		// right surface
		1.0f,  0.0f,  0.0f, // top-right of right
		1.0f,  0.0f,  0.0f, // top-left of right
		1.0f,  0.0f,  0.0f, // bottom-left of right
		1.0f,  0.0f,  0.0f, // bottom-right of right

		// back surface
		0.0f,  0.0f, -1.0f, // top-right of back
		0.0f,  0.0f, -1.0f, // top-left of back
		0.0f,  0.0f, -1.0f, // bottom-left of back
		0.0f,  0.0f, -1.0f, // bottom-right of back

		// left surface
		-1.0f,  0.0f,  0.0f, // top-right of left
		-1.0f,  0.0f,  0.0f, // top-left of left
		-1.0f,  0.0f,  0.0f, // bottom-left of left
		-1.0f,  0.0f,  0.0f, // bottom-right of left

		// top surface
		0.0f,  1.0f,  0.0f, // top-right of top
		0.0f,  1.0f,  0.0f, // top-left of top
		0.0f,  1.0f,  0.0f, // bottom-left of top
		0.0f,  1.0f,  0.0f, // bottom-right of top

		// bottom surface
		0.0f, -1.0f,  0.0f, // top-right of bottom
		0.0f, -1.0f,  0.0f, // top-left of bottom
		0.0f, -1.0f,  0.0f, // bottom-left of bottom
		0.0f, -1.0f,  0.0f, // bottom-right of bottom
	}; 

	const GLfloat cube_texCoords[] = {
		// front
		1.0f, 1.0f, // top-right of front
		0.0f, 1.0f, // top-left of front
		0.0f, 0.0f, // bottom-left of front
		1.0f, 0.0f, // bottom-right of front

		// right
		1.0f, 1.0f, // top-right of right
		0.0f, 1.0f, // top-left of right
		0.0f, 0.0f, // bottom-left of right
		1.0f, 0.0f, // bottom-right of right

		// back
		1.0f, 1.0f, // top-right of back
		0.0f, 1.0f, // top-left of back
		0.0f, 0.0f, // bottom-left of back
		1.0f, 0.0f, // bottom-right of back

		// left
		1.0f, 1.0f, // top-right of left
		0.0f, 1.0f, // top-left of left
		0.0f, 0.0f, // bottom-left of left
		1.0f, 0.0f, // bottom-right of left

		// top
		1.0f, 1.0f, // top-right of top
		0.0f, 1.0f, // top-left of top
		0.0f, 0.0f, // bottom-left of top
		1.0f, 0.0f, // bottom-right of top

		// bottom
		1.0f, 1.0f, // top-right of bottom
		0.0f, 1.0f, // top-left of bottom
		0.0f, 0.0f, // bottom-left of bottom
		1.0f, 0.0f, // bottom-right of bottom
	}; 

	// CUBE 
	glGenVertexArrays(1, &vao_cube); // vao-vertex array object 
	glBindVertexArray(vao_cube); 
	
	// position  
	glGenBuffers(1, &vbo_position_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_position), cube_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// texture 
	glGenBuffers(1, &vbo_texCoord_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texCoords), cube_texCoords, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// light 
	glGenBuffers(1, &vbo_normal_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_normal), cube_normal, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	return (0); 
} 

int initPyramid(void) 
{
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat pyramid_position[] = 
	{
		// front
		0.0f,  1.0f,  0.0f, // front-top
		-1.0f, -1.0f,  1.0f, // front-left
		1.0f, -1.0f,  1.0f, // front-right
		
		// right
		0.0f,  1.0f,  0.0f, // right-top
		1.0f, -1.0f,  1.0f, // right-left
		1.0f, -1.0f, -1.0f, // right-right

		// back
		0.0f,  1.0f,  0.0f, // back-top
		1.0f, -1.0f, -1.0f, // back-left
		-1.0f, -1.0f, -1.0f, // back-right

		// left
		0.0f,  1.0f,  0.0f, // left-top
		-1.0f, -1.0f, -1.0f, // left-left
		-1.0f, -1.0f,  1.0f, // left-right
	}; 

	GLfloat pyramidNormals[] =
	{
		// front
		0.000000f, 0.447214f,  0.894427f, // front-top
		0.000000f, 0.447214f,  0.894427f, // front-left
		0.000000f, 0.447214f,  0.894427f, // front-right
								
		// right			    
		0.894427f, 0.447214f,  0.000000f, // right-top
		0.894427f, 0.447214f,  0.000000f, // right-left
		0.894427f, 0.447214f,  0.000000f, // right-right

		// back
		0.000000f, 0.447214f, -0.894427f, // back-top
		0.000000f, 0.447214f, -0.894427f, // back-left
		0.000000f, 0.447214f, -0.894427f, // back-right

		// left
		-0.894427f, 0.447214f,  0.000000f, // left-top
		-0.894427f, 0.447214f,  0.000000f, // left-left
		-0.894427f, 0.447214f,  0.000000f, // left-right
	};

	// PYRAMID 
	glGenVertexArrays(1, &vao_pyramid); // vao-vertex array object 
	glBindVertexArray(vao_pyramid); 
	
	// position  
	glGenBuffers(1, &vbo_position_position); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_position); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(pyramid_position), pyramid_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glGenBuffers(1, &vbo_normal_position); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_position); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(pyramidNormals), pyramidNormals, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	return (0); 
}

int initTexturedQuad(void) 
{
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat rectangle_position[] = 
	{
		1.0f, 1.0f, 0.0f, 
		-1.0f, 1.0f, 0.0f, 
		-1.0f, -1.0f, 0.0f, 
		1.0f, -1.0f, 0.0f
	}; 

	const GLfloat rectangle_texCoords[] = 
	{
		1.0f, 1.0f, 
		0.0f, 1.0f, 
		0.0f, 0.0f, 
		1.0f, 0.0f
	}; 

	// RECTANGLE 
	glGenVertexArrays(1, &vao_fullscreen_quad); // vao-vertex array object 
	glBindVertexArray(vao_fullscreen_quad); 
	
	// position  
	glGenBuffers(1, &vbo_position_fullscreen_quad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_fullscreen_quad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// texcoord 
	glGenBuffers(1, &vbo_texCoord_fullscreen_quad); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_fullscreen_quad); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texCoords), rectangle_texCoords, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	return (0); 
} 

BOOL createDoubleBufferFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint fboTextures[2]) 
{
	// variable declarations 
	GLint maxRenderBufferSize; 

	// code 
	// (1) Check wether textureWidth and textureHeight parameters are compatible 
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize); 
	if(maxRenderBufferSize < textureWidth || maxRenderBufferSize < textureHeight) 
	{
		fprintf(gpFile, "FBO width or height are exceeding max. render buffer size\n"); 
		return (FALSE); 
	} 

	// Create new framebuffer 
	glGenFramebuffers(1, pfbo); 

	// Bind newly created framebuffer 
	glBindFramebuffer(GL_FRAMEBUFFER, *pfbo); 

	// Create render buffer as placeholder of depth buffer for our framebuffer 
	glGenRenderbuffers(1, prbo); 

	// Bind with this newly created renderbuffer 
	glBindRenderbuffer(GL_RENDERBUFFER, *prbo); 

	//  Give specific storage to this renderbuffer, so depth needed for sphere will reside here 
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight); 

	//  attach created depth renderbuffer to our framebuffer 
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, *prbo);  

	// Create an empty but full-capable and compatible texture as color buffers 
	glGenTextures(2, fboTextures); 
	for(int i = 0; i < 2; ++i) 
	{
		glBindTexture(GL_TEXTURE_2D, fboTextures[i]); 

		// (8) to create full-featured texture, give appropriate parameters to texture 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
		
		//  Now create this texture for our fbo 
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, textureWidth, textureHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
		
		//  generate texture mipmaps 
		glGenerateMipmap(GL_TEXTURE_2D);  

		//  Give above empty texture to framebuffer (as color buffer)
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, fboTextures[i], 0); 
	} 
	
	// tell OpenGL which color attachments we are using for rendering 
	unsigned int colorAttachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, colorAttachments); 

	// Check wether our framebuffer is complete or not 
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "FBO creation incomplete\n"); 
		return (FALSE); 	
	} 
	else
	{
		fprintf(gpFile, "FBO created successfully\n"); 
	}
	
	glBindRenderbuffer(GL_RENDERBUFFER, 0); 

	// (14) Bind with newly created framebuffer for now, we will use it in future when needed. 
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	return (TRUE); 
}  
/*
BOOL createFloatingPointFBOForSceneTexture(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* fboTexture) 
{
	// variable declarations 
	GLint maxRenderBufferSize; 

	// code 
	// (1) Check wether textureWidth and textureHeight parameters are compatible 
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize); 
	if(maxRenderBufferSize < textureWidth || maxRenderBufferSize < textureHeight) 
	{
		fprintf(gpFile, "FBO width or height are exceeding max. render buffer size\n"); 
		return (FALSE); 
	} 

	// Create new framebuffer 
	glGenFramebuffers(1, pfbo); 

	// Bind newly created framebuffer 
	glBindFramebuffer(GL_FRAMEBUFFER, *pfbo); 

	// Create render buffer as placeholder of depth buffer for our framebuffer 
	glGenRenderbuffers(1, prbo); 

	// Bind with this newly created renderbuffer 
	glBindRenderbuffer(GL_RENDERBUFFER, *prbo); 

	//  Give specific storage to this renderbuffer, so depth needed for sphere will reside here 
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight); 

	//  attach created depth renderbuffer to our framebuffer 
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, *prbo);  

	// Create an empty but full-capable and compatible texture as color buffers 
	glGenTextures(2, fboTextures); 
	for(int i = 0; i < 2; ++i) 
	{
		glBindTexture(GL_TEXTURE_2D, fboTextures[i]); 

		// (8) to create full-featured texture, give appropriate parameters to texture 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
		
		//  Now create this texture for our fbo 
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, textureWidth, textureHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
		
		//  generate texture mipmaps 
		glGenerateMipmap(GL_TEXTURE_2D);  

		//  Give above empty texture to framebuffer (as color buffer)
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, fboTextures[i], 0); 
	} 
	
	// tell OpenGL which color attachments we are using for rendering 
	unsigned int colorAttachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
	glDrawBuffers(2, colorAttachments); 

	// Check wether our framebuffer is complete or not 
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "FBO creation incomplete\n"); 
		return (FALSE); 	
	} 
	
	glBindRenderbuffer(GL_RENDERBUFFER, 0); 

	// (14) Bind with newly created framebuffer for now, we will use it in future when needed. 
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	return (TRUE); 
}  
*/
void resize(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	winWidth = width; 
	winHeight = height; 

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void resize_fbo_scene(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix_fbo_scene = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void display(void)
{
	// function declarations 
	void renderScene(void); 
	void displayFullScreenQuad(void); 
	void applyGuassianBlurToTexture(GLuint inputTexture); 

	// code
	// ========== PASS 1: SCENE -> FBO =================== 
	renderScene(); 

	// ================ BLUR BRIGHT SCENE TEXTURE ========== 
	applyGuassianBlurToTexture(fbo_textures[1]); 	// outputs the blurred texture into fbo_texture_vBlur; 

	// ================ FINAL OUTPUT: BLUR + SCENE ================ 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	resize(winWidth, winHeight); 

	glUseProgram(blendTexturesProgram); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, fbo_textures[0]); 
	glUniform1i(fullscreenTextureSamplerUniform, 0); 
	glActiveTexture(GL_TEXTURE1); 
	glBindTexture(GL_TEXTURE_2D, fbo_texture_vBlur); 
	glUniform1i(fullscreenTextureSamplerUniform, 1); 

	glUniform1f(exposureUniform_blurTextures, 1.0); 

	displayFullScreenQuad(); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	// ImGUI
	ImGui::Render(); 
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void renderScene(void) 
{
	// function prototypes 
	void displayPyramid(void); 
	void displaySphere(void); 

	// code 
	// bind with fbo 
	glBindFramebuffer(GL_FRAMEBUFFER, fbo_scene); 

	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 
	resize_fbo_scene(SCENE_FBO_WIDTH, SCENE_FBO_HEIGHT); 

	// ----------------------------------------------------- LIGHT SOURCES -----------------------------------------------------
	// light sources 
	glUseProgram(lightSourceObjectShaderProgram); 

	// ------- Light0 
	translationMatrix = mat4::identity(); 
	scaleMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lights[0].position[0], lights[0].position[1], lights[0].position[2]); 
	scaleMatrix = vmath::scale(1.0f, 1.0f, 1.0f); 

	modelMatrix = translationMatrix * scaleMatrix; 
	modelViewProjectionMatrix = perspectiveProjectionMatrix_fbo_scene * viewMatrix * modelMatrix; 

	glUniformMatrix4fv(lightSourceObjectMVPMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix); 
	if(bLight)
		lights[0].diffuse = vec4(5.0f, 0.0f, 0.0f, 1.0f); 
	else 
		lights[0].diffuse = vec4(0.5, 0.0, 0.0, 1.0); 
	glVertexAttrib4fv(AMC_ATTRIBUTE_COLOR, lights[0].diffuse); 
	displaySphere(); 

	// --------- Light1 
	translationMatrix = mat4::identity(); 
	scaleMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lights[1].position[0], lights[1].position[1], lights[1].position[2]); 
	scaleMatrix = vmath::scale(1.0f, 1.0f, 1.0f); 

	modelMatrix = translationMatrix * scaleMatrix; 
	modelViewProjectionMatrix = perspectiveProjectionMatrix_fbo_scene * viewMatrix * modelMatrix; 

	glUniformMatrix4fv(lightSourceObjectMVPMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix); 
	if(bLight)
		lights[1].diffuse = vec4(0.0f, 0.0f, 5.0f, 1.0f); 
	else 
		lights[1].diffuse = vec4(0.0f, 0.0f, 0.5f, 1.0f);  
	glVertexAttrib4fv(AMC_ATTRIBUTE_COLOR, lights[1].diffuse);
	displaySphere(); 

	// ----------------------------------------------------- PYRAMID ----------------------------------------------------- 

	// use shader program object 
	glUseProgram(shaderProgramObjectPerFragmentLight); 

	// transformation
	modelMatrix = mat4::identity(); 
	viewMatrix = mat4::identity(); 
	viewMatrix = vmath::lookat(
								vec3(0.0, 0.0, 7.0), 
								vec3(0.0, 0.0, 0.0), 
								vec3(0.0, 1.0, 0.0)
							); 
	
	// glTranslatef(); 
	translationMatrix = mat4::identity(); 
	rotationMatrix = mat4::identity();  
	rotationMatrix = vmath::rotate(anglePyramid, 0.0f, 1.0f, 0.0f); 
	
	translationMatrix = vmath::translate(0.0f, -1.0f, 1.0f); 
	modelMatrix = translationMatrix * rotationMatrix; 

	modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix_fbo_scene * viewMatrix * modelMatrix;  
	
	// send this matrix to vertex shader in uniform 
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix_fbo_scene); 

	if(bLight == TRUE) 
	{
		glUniform3fv(laUniform[0], 1, lights[0].ambient); 
		glUniform3fv(ldUniform[0], 1, lights[0].diffuse); 
		glUniform3fv(lsUniform[0], 1, lights[0].specular); 
		glUniform4fv(lightPositionUniform[0], 1, lights[0].position);
		
		glUniform3fv(laUniform[1], 1, lights[1].ambient); 
		glUniform3fv(ldUniform[1], 1, lights[1].diffuse); 
		glUniform3fv(lsUniform[1], 1, lights[1].specular); 
		glUniform4fv(lightPositionUniform[1], 1, lights[1].position);

		glUniform3fv(kaUniform, 1, materialAmbient); 
		glUniform3fv(kdUniform, 1, materialDiffuse); 
		glUniform3fv(ksUniform, 1, materialSpecular); 
		glUniform1f(materialShininessUniform, materialShininess); 

		glUniform1i(lKeyPressUniform, 1); 
	}
	else 
	{
		glUniform1i(lKeyPressUniform, 0); 
	}

	displayPyramid(); 

	// unuse shader program object  
	glUseProgram(0); 

	// unbind from fbo 
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	glUseProgram(0); 
} 

void displayCube(void) 
{
	glBindVertexArray(vao_cube); // cassett chalu krne 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 4, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 8, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 12, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 16, 4); 
	glDrawArrays(GL_TRIANGLE_FAN, 20, 4); 
	glBindVertexArray(0); 
} 

void displayPyramid(void) 
{
	// draw the vertex arrays 
	glBindVertexArray(vao_pyramid); 
	glDrawArrays(GL_TRIANGLES, 0, 12); 
	glBindVertexArray(0);
}

void displaySphere(void) 
{
	// draw the vertex arrays 
	glBindVertexArray(vao_sphere); 
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element_sphere); 
	glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0); 
	glBindVertexArray(0); 
}

void displayFullScreenQuad(void) 
{
	glBindVertexArray(vao_fullscreen_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 
} 

BOOL initializeFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture) 
{
	// variable declarations 
	GLint maxRenderBufferSize; 

	// code 
	// (1) Check wether textureWidth and textureHeight parameters are compatible 
	glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize); 
	if(maxRenderBufferSize < textureWidth || maxRenderBufferSize < textureHeight) 
	{
		fprintf(gpFile, "FBO width or height are exceeding max. render buffer size\n"); 
		return (FALSE); 
	} 

	// (2) Create new framebuffer for our sphere  
	glGenFramebuffers(1, pfbo); 

	// (3) Bind newly created framebuffer 
	glBindFramebuffer(GL_FRAMEBUFFER, *pfbo); 

	// (4) Create render buffer as placeholder of depth buffer for our framebuffer 
	glGenRenderbuffers(1, prbo); 

	// (5) Bind with this newly created renderbuffer 
	glBindRenderbuffer(GL_RENDERBUFFER, *prbo); 

	// (6) Give specific storage to this renderbuffer, so depth needed for sphere will reside here 
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight); 
	
	// (7) Create an empty but full-capable and compatible texture for our incoming sphere 
	glGenTextures(1, pfboTexture); 
	glBindTexture(GL_TEXTURE_2D, *pfboTexture); 

	// (8) to create full-featured texture, give appropriate parameters to texture 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 
	
	// (9) Now create this texture for our fbo 
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL); 
    
	
	// (10) generate texture mipmaps 
	glGenerateMipmap(GL_TEXTURE_2D);  

	// (11) Give above empty texture to framebuffer 
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *pfboTexture, 0); 
	
	// (12) attach previously created depth renderbuffer to our framebuffer 
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, *prbo); 
	
	// (13) Check wether our framebuffer is complete or not 
	if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) 
	{
		fprintf(gpFile, "FBO creation incomplete\n"); 
		return (FALSE); 	
	} 
	
	glBindRenderbuffer(GL_RENDERBUFFER, 0); 

	// (14) Bind with newly created framebuffer for now, we will use it in future when needed. 
	glBindFramebuffer(GL_FRAMEBUFFER, 0); 

	return (TRUE); 
}  

void applyGuassianBlurToTexture(GLuint inputTexture) 
{
	// code 
	// BLUR_FBO_WIDTH = 1920/blurPower; 
	// BLUR_FBO_HEIGHT = 1080/blurPower; 

	// =========== PASS1: HORIZONTAL BLUR (Output-> to FBO)============== 
	if(fbo_hBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_hBlur); 
	} 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT); 

	glUseProgram(shaderProgramObject_hBlur); 

	glUniform1i(targetWidthUniform_hBlur, winWidth);  

	// for texture 
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, inputTexture); 
	glUniform1i(textureSamplerUniform_hBlur, 0); 

	glBindVertexArray(vao_fullscreen_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	if(fbo_hBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0); 
	} 

	// ========== PASS2: VERTICAL BLUR (Output-> to FBO) =============== 

	if(fbo_vBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, fbo_vBlur); 
	} 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, BLUR_FBO_WIDTH, BLUR_FBO_HEIGHT); 

	glUseProgram(shaderProgramObject_vBlur); 

	glUniform1i(targetHeightUniform_vBlur, winHeight); 

	// for texture 
	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, fbo_texture_hBlur); 
	glUniform1i(textureSamplerUniform_vBlur, 0); 

	glBindVertexArray(vao_fullscreen_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	if(fbo_vBlur) 
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0); 
	} 

	// unuse shader program object  
	glUseProgram(0); 
} 

void update(void) 
{} 

void update_scene(void)
{
	// code
	anglePyramid = anglePyramid + 0.05f; 
	if(anglePyramid >= 360.0f) 
		anglePyramid = anglePyramid - 360.0f; 
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);
	void uninitializeImGui(void); 
	
	void uninitializePyramid(void); 
	void uninitializeSphere(void); 
	void uninitializeCube(void); 
	void uninitializeLightingProgram(void); 

	// code
	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// Make hdc as current context by releasing rendering context as current context
	if (wglGetCurrentContext() == ghrc)
	{
		wglMakeCurrent(NULL, NULL);
	}

	uninitializeLightingProgram(); 
	uninitializeCube(); 
	uninitializePyramid(); 
	uninitializeSphere(); 

	// Delete the rendering context
	if (ghrc)
	{
		wglDeleteContext(ghrc);
		ghrc = NULL;
	}

	// Relese the DC
	if (ghdc)
	{
		ReleaseDC(ghwnd, ghdc);
		ghdc = NULL;
	}

	// Destroy window
	if (ghwnd)
	{
		DestroyWindow(ghwnd);
		ghwnd = NULL;
	}

	// close the file
	if (gpFile)
	{
		fprintf(gpFile, "Programme Terminated Successfully.");
		fclose(gpFile);
		gpFile = NULL;
	}
}

void uninitializePyramid(void) 
{

}

void uninitializeSphere(void) 
{
		// free vbo 
	if(vbo_element_sphere) 
	{
		glDeleteBuffers(1, &vbo_element_sphere); 
		vbo_element_sphere = 0; 
	}
	if(vbo_normal_sphere) 
	{
		glDeleteBuffers(1, &vbo_normal_sphere); 
		vbo_normal_sphere = 0; 
	}
	if(vbo_position_sphere) 
	{
		glDeleteBuffers(1, &vbo_position_sphere); 
		vbo_position_sphere = 0; 
	}

	// free vao 
	if(vao_sphere) 
	{
		glDeleteVertexArrays(1, &vao_sphere); 
		vao_sphere = 0; 
	}
}

void uninitializeCube(void) 
{

}

void uninitializeLightingProgram(void) 
{
	if(shaderProgramObjectPerFragmentLight) 
	{
		glUseProgram(shaderProgramObjectPerFragmentLight); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObjectPerFragmentLight, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObjectPerFragmentLight, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObjectPerFragmentLight, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObjectPerFragmentLight);   
	}
} 

// =========== IMGUI RELATED FUNCTIONS ============ 
bool isImGuiInitialized = false; 

GLfloat lightPosition0[3] = {lights[0].position[0], lights[0].position[1], lights[0].position[2]}; 
GLfloat lightPosition1[3] = {lights[1].position[0], lights[1].position[1], lights[1].position[2]}; 

int initializeImGui(void) 
{
    if(isImGuiInitialized == false) 
    {
        IMGUI_CHECKVERSION(); 
        ImGui::CreateContext(); 
        ImGui_ImplWin32_Init(ghwnd); 
        ImGui_ImplOpenGL3_Init(); 

        isImGuiInitialized = true; 
    } 

	return (0); 
} 

void displayImGui(void) 
{
	ImGui_ImplWin32_NewFrame(); 
	ImGui_ImplOpenGL3_NewFrame(); 
	ImGui::NewFrame(); 
	ImGui::Begin("ImGui template"); 
	{
		ImGui::SliderFloat3("Light Position0", lights[0].position, -10.0f, 10.0f); 
		ImGui::SliderInt("Blur Power", &blurPower, 1, 20); 
		ImGui::SliderFloat("Exposure", &exposure, 0.0, 5.0); 
	} 
	ImGui::End(); 
} 

void uninitializeImGui(void) 
{
    if(isImGuiInitialized) 
    {
        ImGui_ImplOpenGL3_Shutdown(); 
        ImGui_ImplWin32_Shutdown(); 
        ImGui::DestroyContext(); 

        isImGuiInitialized = false; 
    } 
} 
