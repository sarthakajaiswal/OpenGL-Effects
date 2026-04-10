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

#define FBO_WIDTH 	1920 
#define FBO_HEIGHT 1080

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

// this variable stores window height and width at any given moment 
int winWidth = 0; 
int winHeight = 0; 

// shader related variables 
GLuint perFragmentLightShaderProgram = 0; 	// lighting 
GLuint toneMappingShaderProgram = 0; 	// tone mapping 
GLuint lightSourceObjectShaderProgram = 0; 	// light source object

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_COLOR, 
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_TEXCOORD, 
	AMC_ATTRIBUTE_ELEMENT
}; 

// cube related 
GLuint vao_cube = 0;  
GLuint vbo_position_cube = 0; 
GLuint vbo_texCoord_cube = 0; 
GLuint vbo_normal_cube = 0; 

// full-screen quad related 
GLuint vao_fullscreen_quad = 0; 
GLuint vbo_position_fullscreen_quad = 0; 
GLuint vbo_texCoord_fullscreen_quad = 0; 

// sphere related 
GLuint vao_spere = 0; 
GLuint vbo_position_sphere = 0; 
GLuint vbo_normal_sphere = 0; 
GLuint vbo_element_sphere = 0; 

// light program related uniforms 
GLuint modelMatrixUniform = 0; 
GLuint viewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 
GLuint laUniform[3]; 
GLuint ldUniform[3]; 
GLuint lsUniform[3]; 
GLuint lightPositionUniform[3]; 
GLuint kaUniform = 0; 
GLuint kdUniform = 0; 
GLuint ksUniform = 0; 
GLuint materialShininessUniform = 0; 
GLuint lKeyPressUniform = 0; 

// tone mapping related uniforms 
GLuint toneMappingHDRTextureSamplerUniform = 0; 
GLuint toneMappingExposureUniform = 0; 
float toneMappingExposure = 1.0f; 

// light source object related uniforms 
GLuint lightSourceObjectMVPMatrixUniform = 0;

// matrices 
mat4 perspectiveProjectionMatrix; // mat4 is in vmath.h | vmath::mat4 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

vec3 viewPosition = vec3(0.0f); 

// sphere related variables 
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];
int gNumElements, gNumVertices; 

// light related variables 
struct Light 
{
	vec4 ambient; 
	vec4 diffuse; 
	vec4 specular; 
	GLfloat position[4]; 
}; 

struct Light lights[3]; 
BOOL bLight = FALSE; 

GLfloat materialAmbient[] = {0.2f, 0.2f, 0.2f, 1.0f}; 
GLfloat materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f}; 
GLfloat materialSpecular[] = {0.7f, 0.7f, 0.7f, 1.0f}; 
GLfloat materialShininess = 128.0f; 

// variables for textures 
struct Texture 
{
    unsigned int id; 
    int width; 
    int height; 
    int components; 
}; 
// typedefs 
typedef struct Texture Texture; 

Texture texture_wall; 
GLuint textureSamplerUniform = 0; 

// fbo related variables 
GLuint fbo; 
GLuint rbo; 
GLuint fbo_texture; 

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
			}
		}
	}

	// Uninitialize
	uninitialize();

	return ((int)msg.wParam);
}

void printFloat4(GLfloat arr[3], const char* name) 
{
	fprintf(gpFile, "%s = %.2f, %.2f, %.2f\n", name, arr[0], arr[1], arr[2]);
	fflush(gpFile); 
}

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	// function declaration 
	void toggleFullScreen(void);
	void resize(int, int); 
	void uninitialize(void); 
	void getUniformLocationsForLightProgram(void); 

	float step = 0.1f; 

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

		case 'P':
		case 'p':
			printFloat4(lights[0].position, "lightPosition0"); 
			printFloat4(lights[1].position, "lightPosition1"); 
			printFloat4(lights[2].position, "lightPosition2"); 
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

		case 'w':
		case 'W': 
			viewPosition[2] += step; 
			break; 

		case 's':
		case 'S': 
			viewPosition[2] -= step; 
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
	void printGLInfo(void); 
	void uninitialize(void); 
	void getUniformLocationsForLightProgram(void); 
	int initializeImGui(void); 
	Texture loadTexture(const char* pathToImage, BOOL bFlipImage);
	int initCube(void); 
	int initTexturedQuad(void); 
	int initSphere(void); 
	BOOL createAndPrepareFloatingPointFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture); 
	int initPerFragmentLightProgram(void); 
	int initToneMappingProgram(void); 
	int initLightSourceObjectProgram(void); 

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
	
	// printGLInfo(); 

	assert(initPerFragmentLightProgram() == 0);  
	assert(initToneMappingProgram() == 0);  
	assert(initLightSourceObjectProgram() == 0);  

	assert(initCube() == 0); 
	assert(initTexturedQuad() == 0);
	assert(initSphere() == 0);
	
	assert(initializeImGui() == 0); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// load textures 
	texture_wall = loadTexture("wall.png", FALSE); 
	if(texture_wall.id == 0) 
	{
		fprintf(gpFile, "Failed to load wall texture"); 
		return (-7); 
	} 

	createAndPrepareFloatingPointFBO(FBO_WIDTH, FBO_HEIGHT, &fbo, &rbo, &fbo_texture); 

	perspectiveProjectionMatrix = mat4::identity(); /* analogous to glLoadIndentity() in FFP */

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	// red 
	lights[0].ambient = vec4(10.0f, 10.0f, 10.0f, 1.0f); 
	lights[0].diffuse = vec4(10.0f, 10.0f, 10.0f, 1.0f); 
	lights[0].specular = vec4(10.0f, 10.0f, 10.0f, 1.0f); 
	lights[0].position[0] = 0.37f; 
	lights[0].position[1] = 0.0f; 
	lights[0].position[2] = -27.0f; 
	lights[0].position[3] = 1.0f; 

	// green 
	lights[1].ambient = vec4(0.0f, 0.0f, 0.0f, 1.0f); 
	lights[1].diffuse = vec4(0.0f, 1.0f, 0.0f, 1.0f); 
	lights[1].specular = vec4(0.0f, 2.0f, 0.0f, 1.0f); 
	lights[1].position[0] = 0.68f; 
	lights[1].position[1] = 0.830f; 
	lights[1].position[2] = -5.380; 
	lights[1].position[3] = 1.0f; 

	// blue 
	lights[2].ambient = vec4(0.0f, 0.0f, 0.0f, 1.0f); 
	lights[2].diffuse = vec4(0.0f, 0.0f, 1.0f, 1.0f); 
	lights[2].specular = vec4(0.0f, 2.0f, 1.0f, 1.0f); 
	lights[2].position[0] = -0.68f; 
	lights[2].position[1] = 0.71f; 
	lights[2].position[2] = -12.60f; 
	lights[2].position[3] = 1.0f; 

	return (0);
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

int initPerFragmentLightProgram(void)
{	
	// function declarations 
	void uninitialize(void); 

	// code 
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCodePerFragmentLight = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" \
	"in vec2 aTexCoord;\n" \
	
	"out vec3 out_transformedNormals;\n" \
	"out vec3 out_viewerVector;\n" \
	"out vec3 out_lightDirection[3];\n" \
	"out vec2 out_texCoord;\n" \
	
	"uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \
	"uniform int uLKeyIsPressed;\n" \

	"uniform vec4 uLightPosition[3];\n" \
	
	"void main(void) \n" \
	"{\n" \
		"gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \
		"if(uLKeyIsPressed == 1)\n" \
		"{\n" \
			"vec4 eyeCoordinates = uViewMatrix * uModelMatrix * aPosition;\n" \
			"mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n" \
			"out_transformedNormals = normalMatrix * aNormal;\n" \
			"out_viewerVector = -eyeCoordinates.xyz;\n" \

			"for(int i = 0; i < 3; ++i)\n" \
			"{\n" \
				"out_lightDirection[i] = vec3(uLightPosition[i] - eyeCoordinates);\n" \
			"}\n" \
		"}\n" \

		"out_texCoord = aTexCoord;\n" \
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
	"in vec3 out_viewerVector;\n" \
	"in vec3 out_lightDirection[3];\n" \
	"in vec2 out_texCoord;\n" \
	
	"uniform vec3 uLa[3];\n" \
	"uniform vec3 uLd[3];\n" \
	"uniform vec3 uLs[3];\n" \
	
	"uniform vec3 uKa;\n" \
	"uniform vec3 uKd;\n" \
	"uniform vec3 uKs;\n" \
	"uniform float uMaterialShininess;\n" \
	"uniform int uLKeyIsPressed;\n" \
	
	"uniform sampler2D textureSampler;\n" \

	"out vec4 FragColor;"
	
	"void main(void)\n" \
	"{\n" \
		"vec3 materialAmbient = uKa * texture(textureSampler, out_texCoord).rgb;\n" \
		"vec3 materialDiffuse = uKd * texture(textureSampler, out_texCoord).rgb;\n" \
		"vec3 materialSpecular = uKs * texture(textureSampler, out_texCoord).rgb;\n" \

		"vec3 phong_ADS_light = vec3(0.0f, 0.0f, 0.0f);\n" \
		"if(uLKeyIsPressed == 1)\n" \
		"{\n" \
			"vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n" \
			"vec3 normalizedViewerVector = normalize(out_viewerVector);\n" \
			
			"vec3 normalizedLightDirection[3];\n" \
			"vec3 ambientLight[3];\n" \
			"vec3 diffuseLight[3];\n" \
			"vec3 reflectionVector[3];\n" \
			"vec3 specularLight[3];\n" \

			"for(int i = 0; i < 3; ++i)\n" \
			"{\n" \
				"normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n" \
				"ambientLight[i] = uLa[i] * materialAmbient;\n" \
				"diffuseLight[i] = uLd[i] * materialDiffuse * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n" \
				"reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n" \
				"specularLight[i] = uLs[i] * materialSpecular * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0), uMaterialShininess);\n" \

				"phong_ADS_light = phong_ADS_light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n" \
			"}\n" \
		"}\n" \
		"else\n" \
		"{\n" \
			"phong_ADS_light = vec3(materialAmbient);\n" \
		"}\n" \
	
		"FragColor = vec4(phong_ADS_light, 1.0f);\n" \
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
	perFragmentLightShaderProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(perFragmentLightShaderProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(perFragmentLightShaderProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(perFragmentLightShaderProgram, AMC_ATTRIBUTE_NORMAL, "aNormal");
	glBindAttribLocation(perFragmentLightShaderProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

	glAttachShader(perFragmentLightShaderProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(perFragmentLightShaderProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(perFragmentLightShaderProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(perFragmentLightShaderProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(perFragmentLightShaderProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	modelMatrixUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uModelMatrix"); 
	viewMatrixUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uProjectionMatrix"); 
	
	// light0 
	laUniform[0] = glGetUniformLocation(perFragmentLightShaderProgram, "uLa[0]"); 
	ldUniform[0] = glGetUniformLocation(perFragmentLightShaderProgram, "uLd[0]"); 
	lsUniform[0] = glGetUniformLocation(perFragmentLightShaderProgram, "uLs[0]");
	lightPositionUniform[0] = glGetUniformLocation(perFragmentLightShaderProgram, "uLightPosition[0]");
	// light1 
	laUniform[1] = glGetUniformLocation(perFragmentLightShaderProgram, "uLa[1]"); 
	ldUniform[1] = glGetUniformLocation(perFragmentLightShaderProgram, "uLd[1]"); 
	lsUniform[1] = glGetUniformLocation(perFragmentLightShaderProgram, "uLs[1]");
	lightPositionUniform[1] = glGetUniformLocation(perFragmentLightShaderProgram, "uLightPosition[1]"); 
	// light2 
	laUniform[2] = glGetUniformLocation(perFragmentLightShaderProgram, "uLa[2]"); 
	ldUniform[2] = glGetUniformLocation(perFragmentLightShaderProgram, "uLd[2]"); 
	lsUniform[2] = glGetUniformLocation(perFragmentLightShaderProgram, "uLs[2]");
	lightPositionUniform[2] = glGetUniformLocation(perFragmentLightShaderProgram, "uLightPosition[2]");

	kaUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uKa"); 
	kdUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uKd"); 
	ksUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uKs");
	materialShininessUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uMaterialShininess"); 
	lKeyPressUniform = glGetUniformLocation(perFragmentLightShaderProgram, "uLKeyIsPressed"); 

	textureSamplerUniform = glGetUniformLocation(perFragmentLightShaderProgram, "textureSampler"); 

	return (0); 
} 

int initToneMappingProgram(void) 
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
	// (4) 
	"#version 460 core\n" \

	"in vec2 out_TexCoord;\n" \
	"uniform sampler2D uHDRTextureSampler;"
	"uniform float uExposure;\n" \
	
	"out vec4 FragColor;" \
	
	"void main(void)\n" \
	"{\n" \
	"	const float gamma = 2.2;\n" \

	"	vec3 hdrColor = texture(uHDRTextureSampler, out_TexCoord).rgb;\n" \

		// reinhard tone-mapping 
	// "	vec3 mapped = hdrColor / (hdrColor + vec3(1.0));\n" \
		// exposure tone-mapping 
	"	vec3 mapped = vec3(1.0) - exp(-hdrColor * uExposure);\n" \

		// gamma correction 
	// "	mapped = pow(mapped, vec3(1.0 / gamma));\n" \
	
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
				fprintf(gpFile, "initToneMappingProgram(): Fragment shader compilation log = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	}

	// ========================== create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	toneMappingShaderProgram = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(toneMappingShaderProgram, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(toneMappingShaderProgram, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(toneMappingShaderProgram, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

	glAttachShader(toneMappingShaderProgram, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(toneMappingShaderProgram); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(toneMappingShaderProgram, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(toneMappingShaderProgram, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(toneMappingShaderProgram, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "initToneMappingProgram(): shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	toneMappingHDRTextureSamplerUniform = glGetUniformLocation(toneMappingShaderProgram, "uTextureSampler"); 
	toneMappingExposureUniform = glGetUniformLocation(toneMappingShaderProgram, "uExposure"); 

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
	"out vec4 FragColor;"
	"void main(void)\n" \
	"{\n" \
	"FragColor = out_color;\n" \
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

BOOL createAndPrepareFloatingPointFBO(GLuint textureWidth, GLuint textureHeight, GLuint* pfbo, GLuint* prbo, GLuint* pfboTexture) 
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
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, textureWidth, textureHeight, 0, GL_RGBA, GL_FLOAT, NULL); 
    
	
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

int initSphere(void) 
{
	getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
    gNumVertices = getNumberOfSphereVertices();
    gNumElements = getNumberOfSphereElements();

	// vertex array object for arrays of vertex attributes 
	glGenVertexArrays(1, &vao_spere); 
	glBindVertexArray(vao_spere); 
	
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

	return(0); 
}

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

void resize_fbo(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 
}

GLfloat cubeScale[3] = {1.0f, 1.0f, 20.0f}; 
void display(void)
{
	void resize_fbo(int, int); 
	void displayCube(void); 
	void displaySphere(void); 
	void displayFullScreenQuad(void); 

	// code
	// ========== PASS1: Scene to FBO ========== 
	glBindFramebuffer(GL_FRAMEBUFFER, fbo); 

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 
	resize_fbo(FBO_WIDTH, FBO_HEIGHT); 

	// ---------- render lit cube ---------- 
	// use shader program object 
	glUseProgram(perFragmentLightShaderProgram); 

	mat4 modelMatrix = mat4::identity(); 
	mat4 viewMatrix = mat4::identity(); 
	viewMatrix = vmath::lookat(viewPosition, vec3(0.0, 0.0, -30.0), vec3(0.0, 1.0, 0.0)); 

	mat4 translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(0.0f, 0.0f, -4.0f); 
	mat4 scaleMatrix = mat4::identity(); 
	scaleMatrix = vmath::scale(cubeScale[0], cubeScale[1], cubeScale[2]);

	modelMatrix = translationMatrix * scaleMatrix; 

	// send this matrix to vertex shader in uniform 
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix); 

	// bind with vao 
	glUniform3fv(kaUniform, 1, materialAmbient); 
	glUniform3fv(kdUniform, 1, materialDiffuse); 
	glUniform3fv(ksUniform, 1, materialSpecular); 
	glUniform1f(materialShininessUniform, materialShininess); 
	if(bLight == TRUE) 
	{
		for(int i = 0; i < 3; ++i) 
		{
			glUniform3fv(laUniform[i], 1, lights[i].ambient); 
			glUniform3fv(ldUniform[i], 1, lights[i].diffuse); 
			glUniform3fv(lsUniform[i], 1, lights[i].specular); 
			glUniform4fv(lightPositionUniform[i], 1, lights[i].position); 
		} 

		glUniform1i(lKeyPressUniform, 1); 
	}
	else 
	{
		glUniform1i(lKeyPressUniform, 0); 
	}

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, texture_wall.id); 
	glUniform1i(textureSamplerUniform, 0); 
	
	displayCube();  

	glBindTexture(GL_TEXTURE_2D, 0); 

	// unuse shader program object  
	glUseProgram(0); 

	// ---------- render light sources ---------- 
	glUseProgram(lightSourceObjectShaderProgram); 
	
	// light0 -> white 
	scaleMatrix = mat4::identity(); 
	scaleMatrix = vmath::scale(0.2f, 0.2f, 0.2f); 

	translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lights[0].position[0], lights[0].position[1], lights[0].position[2]); 
	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix; 
	mat4 mvpMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix; 
	glVertexAttrib4f(AMC_ATTRIBUTE_COLOR, lights[0].diffuse[0], lights[0].diffuse[1], lights[0].diffuse[2], 1.0f); 
	glUniformMatrix4fv(lightSourceObjectMVPMatrixUniform, 1, GL_FALSE, mvpMatrix);  
	displaySphere(); 

	// light2  
	translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lights[1].position[0], lights[1].position[1], lights[1].position[2]); 
	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix; 
	mvpMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix; 
	glVertexAttrib4f(AMC_ATTRIBUTE_COLOR, lights[1].diffuse[0], lights[1].diffuse[1], lights[1].diffuse[2], 1.0f); 
	glUniformMatrix4fv(lightSourceObjectMVPMatrixUniform, 1, GL_FALSE, mvpMatrix);  
	displaySphere(); 

	// light0 -> white 
	translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lights[2].position[0], lights[2].position[1], lights[2].position[2]); 
	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix; 
	mvpMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix; 
	glVertexAttrib4f(AMC_ATTRIBUTE_COLOR, lights[2].diffuse[0], lights[2].diffuse[1], lights[2].diffuse[2], 1.0f); 
	glUniformMatrix4fv(lightSourceObjectMVPMatrixUniform, 1, GL_FALSE, mvpMatrix);  
	displaySphere(); 
	
	glUseProgram(0); 

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	
	// ========= PASS2: FBO -> screen ========== 
	// clear opengl buffers 
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	resize(winWidth, winHeight); 

	glUseProgram(toneMappingShaderProgram); 

	glUniform1f(toneMappingExposureUniform, toneMappingExposure); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, fbo_texture); 
	glUniform1i(toneMappingHDRTextureSamplerUniform, 0); 

	displayFullScreenQuad(); 
	
	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 

	// ImGUI
	ImGui::Render(); 
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void displaySphere(void) 
{
	// draw the vertex arrays 
	glBindVertexArray(vao_spere); 
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element_sphere); 
	glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0); 
	glBindVertexArray(0); 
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

void displayFullScreenQuad(void) 
{
	glBindVertexArray(vao_fullscreen_quad); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 
} 

void update(void)
{
	// code
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);
	void uninitializeImGui(void); 
	void deleteTexture(Texture*); 
	void uninitializeCube(void); 
	void uninitializeFullScreenQuad(void); 

	// code

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

		// free textures 
	if(texture_wall.id) 
	{
		deleteTexture(&texture_wall);  
	}

	// uninitialize objects 
	uninitializeCube(); 
	uninitializeFullScreenQuad(); 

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
	if(vao_spere) 
	{
		glDeleteVertexArrays(1, &vao_spere); 
		vao_spere = 0; 
	}

	if(perFragmentLightShaderProgram) 
	{
		glUseProgram(perFragmentLightShaderProgram); 
		
		GLint numShaders; 
		glGetProgramiv(perFragmentLightShaderProgram, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(perFragmentLightShaderProgram, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(perFragmentLightShaderProgram, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(perFragmentLightShaderProgram);   
	}

	// Make hdc as current context by releasing rendering context as current context
	if (wglGetCurrentContext() == ghrc)
	{
		wglMakeCurrent(NULL, NULL);
	}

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

void uninitializeCube(void) 
{
	// free vbo 
	if(vbo_normal_cube) 
	{
		glDeleteBuffers(1, &vbo_normal_cube); 
		vbo_normal_cube = 0; 
	}
	if(vbo_texCoord_cube) 
	{
		glDeleteBuffers(1, &vbo_texCoord_cube); 
		vbo_texCoord_cube = 0; 
	}
	if(vbo_position_cube) 
	{
		glDeleteBuffers(1, &vbo_position_cube); 
		vbo_position_cube = 0; 
	}
	// free vao 
	if(vao_cube) 
	{
		glDeleteVertexArrays(1, &vao_cube); 
		vao_cube = 0; 
	}
}

void uninitializeFullScreenQuad(void) 
{
	if(vbo_position_fullscreen_quad) 
	{
		glDeleteBuffers(1, &vbo_position_fullscreen_quad); 
		vbo_position_fullscreen_quad = 0; 
	}
	if(vbo_texCoord_fullscreen_quad) 
	{
		glDeleteBuffers(1, &vbo_texCoord_fullscreen_quad); 
		vbo_texCoord_fullscreen_quad = 0; 
	}
	if(vao_fullscreen_quad) 
	{
		glDeleteBuffers(1, &vao_fullscreen_quad); 
		vao_fullscreen_quad = 0; 
	}
} 

void deleteTexture(Texture* texture) 
{
	if(texture->id) 
	{
		glDeleteTextures(1, &texture->id); 
		texture->id = 0; 
	} 

	memset((void*)texture, 0, sizeof(Texture)); 
} 

// =========== IMGUI RELATED FUNCTIONS ============ 
bool isImGuiInitialized = false; 

GLfloat lightPosition0[3] = {lights[0].position[0], lights[0].position[1], lights[0].position[2]}; 
GLfloat lightPosition1[3] = {lights[1].position[0], lights[1].position[1], lights[1].position[2]}; 
GLfloat lightPosition2[3] = {lights[2].position[0], lights[2].position[1], lights[2].position[2]}; 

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
		// ImGui::SliderFloat3("Light Position", lightPositionScene1, -100.0f, 100.0f); 
		ImGui::SliderFloat3("Light Position0", lights[0].position, -40.0f, 40.0f); 
	} 
	ImGui::End(); 
	ImGui::Begin("ImGui template"); 
	{
		ImGui::SliderFloat3("Light Position1", lights[1].position, -20.0f, 20.0f); 
	} 
	ImGui::End(); 
	ImGui::Begin("ImGui template"); 
	{
		ImGui::SliderFloat3("Light Position2", lights[2].position, -20.0f, 20.0f); 
	} 
	ImGui::End(); 
	ImGui::Begin("ImGui template"); 
	{
		ImGui::SliderFloat("Exposure", &toneMappingExposure, 0.0f, 5.0f); 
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

