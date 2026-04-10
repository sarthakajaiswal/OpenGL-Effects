// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

#include "vmath.h" 
using namespace vmath; 

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

//OpenGL libraries
#pragma comment(lib, "glew32.lib") 
#pragma comment(lib, "opengl32.lib") 

// Macros
#define WIN_WIDTH 800
#define WIN_HEIGHT 600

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
GLuint shaderProgramObject; 

enum 
{
	AMC_ATTRIBUTE_POSITION = 0, 
	AMC_ATTRIBUTE_NORMAL, 
	AMC_ATTRIBUTE_TANGENT, 
	AMC_ATTRIBUTE_BITANGENT, 
	AMC_ATTRIBUTE_TEXCOORD, // (1) 
}; 
 
GLuint vao_cube = 0;  
GLuint vbo_position_cube = 0; 
GLuint vbo_texCoord_cube = 0; 
GLuint vbo_normal_cube = 0; 
GLuint vbo_tangent_cube = 0; 
GLuint vbo_bitangent_cube = 0; 
GLuint vbo_index = 0; 

GLuint modelMatrixUniform = 0; 
GLuint viewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 

mat4 perspectiveProjectionMatrix; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// rotation variables 
BOOL bAnimate = FALSE; 
GLfloat angleCube = 0.0f; 

// variables for textures 
// structure definitions 
struct Texture 
{
    unsigned int id; 
    int width; 
    int height; 
    int components; 
}; 

// typedefs 
typedef struct Texture Texture; 

Texture wall_texture; 
Texture wall_texture_normals; 
GLuint textureSamplerUniform = 0; 

// lighting related variables 
GLuint laUniform = 0; 
GLuint ldUniform = 0; 
GLuint lsUniform = 0; 
GLuint lightPositionUniform = 0; 
GLuint viewPositionUniform = 0; 

GLuint diffuseSamplerUniform = 0; 
GLuint normalMapSamplerUniform = 0; 
GLuint lKeyPressUniform = 0; 
GLuint normalMapKeyPressUniform = 0; 

GLuint lightColorUniform = 0;

// light related variables 
BOOL bLight = FALSE; 
BOOL bNormalMapping = FALSE; 

GLfloat lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0}; 
GLfloat lightDiffuse[] = {1.0f, 0.0f, 0.0f, 1.0f}; // white  
GLfloat lightSpecular[] = {1.0f, 0.0f, 0.0f, 1.0f};

GLfloat lightPosition[] = {1.0f, 1.0f, 1.0f, 1.0f}; 

// Entry-point function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevinstance, LPSTR lpszCmdLine, int iCmdShow)
{
	// Function declarations
	int initialize(void);
	void resize(int, int);

	void display(void);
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
					TEXT("Sarthak Ayodhyaprasad Jaiswal"),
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

// Callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
	// function declaration 
	void toggleFullScreen(void);
	void resize(int, int); 
	void uninitialize(void); 

	// code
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

		case 'z': 
			lightPosition[1] += 0.1f; 
			break;
		case 'Z': 
			lightPosition[1] -= 0.1f; 
			break; 
		case 'x': 
			lightPosition[0] -= 0.1f; 
			break;
		case 'X': 
			lightPosition[0] += 0.1f; 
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

		case 'N': 
		case 'n': 
			if(bNormalMapping == FALSE) 
			{
				bNormalMapping = TRUE; 
			}
			else 
			{
				bNormalMapping = FALSE; 
			}
			break; 

		case 'A': 
		case 'a': 
			if(bAnimate == FALSE) 
			{
				bAnimate = TRUE; 
			}
			else 
			{
				bAnimate = FALSE; 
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

		ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
	}
	else
	{
		SetWindowPlacement(ghwnd, &wpPrev);
		SetWindowLong(ghwnd, GWL_STYLE, dwstyle | WS_OVERLAPPED); // '|' adds style , '~' removes style
		SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		
		ShowCursor(TRUE);
	}
}

struct Vertex 
{
	vec3 pos; 
	vec2 uv; 
	vec3 tangent; 
	vec3 bitangent; 
}; 

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void printGLInfo(void); 
	void uninitialize(void); 
	Texture loadTexture(const char* pathToImage, BOOL bFlipImage); 
	void calculateTangentBitangent(
					const GLfloat position_array[], const GLfloat texcoord_array[], const unsigned int indicces_array[], 
					GLfloat* tangent_array, GLfloat* bitangent_array
				); 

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

	printGLInfo(); 
	
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
    "in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" \
	"in vec2 aTexCoord;\n" \
	"in vec3 aTangent;\n" \
	// "in vec3 aBitangent;\n" \ // bitangent can be calculated using N and T, no need to pass it in shaders via uniform 

	"out vec2 out_texCoord;\n" \
	"out vec3 out_transformedNormal;\n" \
	"out vec3 out_lightDirection;\n" \
	"out vec3 out_viewDirection;\n" \

    "uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \
	"uniform vec3 uViewPosition;\n" \
	"uniform vec4 uLightPosition;\n" \

	"void main(void)\n" \
	"{\n" \
	"	vec3 fragPosition = vec3(uModelMatrix * aPosition);\n" \
	"	out_texCoord = aTexCoord;\n" \

	"	out_lightDirection = uLightPosition.xyz - fragPosition;\n" \
	"	out_viewDirection = uViewPosition - fragPosition;\n" \

	"	mat3 normalMatrix = mat3(transpose(inverse(uModelMatrix)));\n" \
	"	vec3 T = normalize(normalMatrix * aTangent);\n" \
	// "	vec3 B = normalize(vec3(uModelMatrix * vec4(aBitangent, 0.0)));\n"  // bitangent can be calculated using N and T, no need to pass it in shaders via uniform 
	"	vec3 N = normalize(normalMatrix * aNormal);\n" \
	"	T = normalize(T - dot(T, N) * N);\n" \
	"	vec3 B = cross(N, T);\n" \

		// multiply the directions with TBN matrix 
	"	mat3 TBN = transpose(mat3(T, B, N));\n" \
	"	out_lightDirection = TBN * out_lightDirection;\n" \
	"	out_viewDirection = TBN * out_viewDirection;\n" \
	"	out_transformedNormal = N * aNormal;\n" \

	"	gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \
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
	
	"out vec4 FragColor;\n" \

	"in vec2 out_texCoord;\n" \
	"in vec3 out_transformedNormal;\n" \
	"in vec3 out_lightDirection;\n" \
	"in vec3 out_viewDirection;\n" \

	"uniform sampler2D uDiffuseMap;\n" \
	"uniform sampler2D uNormalMap;\n" \

	"uniform int uLKeyIsPressed;\n" \
	"uniform int uNormalMappingKey;\n" \

	"void main(void)\n" \
	"{\n" \
	"	vec3 finalColor = vec3(1.0);\n" \
	"	vec3 materialColor = texture(uDiffuseMap, out_texCoord).rgb;\n" \

	"	if(uLKeyIsPressed == 1)\n" \
    "	{\n" \
	"		vec3 normal = vec3(0.0);\n" \
	"		if(uNormalMappingKey == 1)\n" \
	"		{\n" \
				// obtain normal from normal map in range [0,1]
	"			normal = texture(uNormalMap, out_texCoord).rgb;\n" \
	"			normal = normalize(normal * 2.0 - 1.0);\n" \
	"		}\n" \
	"		else\n" \
	"		{\n" \
	"			normal = normalize(out_transformedNormal);\n" \
	"		}\n" \
	
			/* ambient */
	"		vec3 ambient = 0.1 * materialColor;\n" \
	
			/* diffuse */			
	"		vec3 normalizedLightDirection = normalize(out_lightDirection);\n" \
	"		float diff = max(dot(normalizedLightDirection, normal), 0.0);\n" \
	"		vec3 diffuse = diff * materialColor;\n" \

			/* specular */
	"		vec3 normalizedViewDirection = normalize(out_viewDirection);\n" \
	"		vec3 reflectionVector = reflect(-normalizedLightDirection, normal);\n" \
	"		vec3 halfwayDir = normalize(out_lightDirection + out_viewDirection);\n" \
	"		float spec = pow(max(dot(normal, halfwayDir), 0.0), 64.0);\n" \
	"		vec3 specular = vec3(0.2) * spec;\n" \

	"		finalColor = ambient + diffuse + specular;\n" \
    "	}\n" \
    "	else\n" \
    "	{\n" \
	"		finalColor = materialColor;\n" \
    "	}\n" \

    "	FragColor = vec4(finalColor, 1.0f);\n" \
	"}\n"; 

	/*
		In FFP: 
		
		1) get image dimension and data 
		2) texture ks waprav, he parameters waprun sangitl 
			glTexParameteri() 
		3) gluBuild2DMipmaps() dware dilelya parameters nusaar 
			texture banwlya jaate 
			
			what gluBuild2DMipmaps() do? 
			-> internally calls textureSampler, this 
			texturesampler takes texcoors and samples the texture. 

			this is done by texture() in PP. 
	*/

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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal"); // address fixation 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TANGENT, "aTangent"); // address fixation 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_BITANGENT, "aBitangent"); // address fixation 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); // address fixation 
	
	glAttachShader(shaderProgramObject, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix"); 
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix"); 
	
	laUniform = glGetUniformLocation(shaderProgramObject, "uLa"); 
	ldUniform = glGetUniformLocation(shaderProgramObject, "uLd"); 
	lsUniform = glGetUniformLocation(shaderProgramObject, "uLs");
	lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition"); 
	viewPositionUniform = glGetUniformLocation(shaderProgramObject, "uViewPosition"); 

	lKeyPressUniform = glGetUniformLocation(shaderProgramObject, "uLKeyIsPressed"); 
	normalMapKeyPressUniform = glGetUniformLocation(shaderProgramObject, "uNormalMappingKey"); 

	diffuseSamplerUniform = glGetUniformLocation(shaderProgramObject, "uDiffuseMap"); 
	normalMapSamplerUniform = glGetUniformLocation(shaderProgramObject, "uNormalMap"); 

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
		1.0f, 1.0f, // top-right of front
		0.0f, 1.0f, // top-left of front
		0.0f, 0.0f, // bottom-left of front
		1.0f, 0.0f, // bottom-right of front
	}; 
	const GLfloat rectangle_normal[] = 
	{
		0.0f,  0.0f,  1.0f, // top-right of front
		0.0f,  0.0f,  1.0f, // top-left of front
		0.0f,  0.0f,  1.0f, // bottom-left of front
		0.0f,  0.0f,  1.0f, // bottom-right of front
	}; 
	const unsigned int rectangle_indices[] = 
	{
		0, 1, 3,  
		3, 1, 2 
	}; 

	const int tb_array_size = sizeof(rectangle_indices)/3 * 3; 
	GLfloat rectangle_tangent[tb_array_size]; 
	GLfloat rectangle_bitangent[tb_array_size]; 

	calculateTangentBitangent(
					rectangle_position, rectangle_texCoords, rectangle_indices, 
					rectangle_tangent, rectangle_bitangent
				); 

	// CUBE 
	glGenVertexArrays(1, &vao_cube); // vao-vertex array object 
	glBindVertexArray(vao_cube); 
	
	// position  
	glGenBuffers(1, &vbo_position_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// color 
	glGenBuffers(1, &vbo_texCoord_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texCoords), rectangle_texCoords, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// normals 
	glGenBuffers(1, &vbo_normal_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_normal), rectangle_normal, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

		// normals 
	glGenBuffers(1, &vbo_tangent_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_tangent_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_tangent), rectangle_tangent, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_TANGENT, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_TANGENT); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

		// normals 
	glGenBuffers(1, &vbo_bitangent_cube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_bitangent_cube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_bitangent), rectangle_bitangent, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_BITANGENT, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_BITANGENT); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glGenBuffers(1, &vbo_index); 
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_index); 
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(rectangle_indices), rectangle_indices, GL_STATIC_DRAW); 	
	// no unbind for vbo_index, if unbind we have to bind it again while drawing 

	glBindVertexArray(0); 

	void initCube(void); 
	initCube(); 

	void initLightCubeProgram(void); 
	initLightCubeProgram(); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	// load textures 
	wall_texture = loadTexture("wall.png", FALSE); 
	if(wall_texture.id == 0) 
	{
		fprintf(gpFile, "Failed to load wall texture"); 
		return (-7); 
	} 

	wall_texture_normals = loadTexture("wall_normals.png", FALSE); 
	if(wall_texture_normals.id == 0)
	{
		fprintf(gpFile, "Failed to load wall texture"); 
		return (-7); 
	} 

	perspectiveProjectionMatrix = mat4::identity(); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
}

GLuint vao_lightCube = 0; 
GLuint vbo_position_lightCube = 0; 
GLuint vbo_normal_lightCube = 0; 

GLuint shaderProgramObject_lightCube = 0; 

GLuint mvpMatrixUniform_lightCube = 0; 

void initLightCubeProgram(void) 
{
	void uninitialize(void); 

	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"uniform mat4 uMVPMatrix;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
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
	"FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);\n" \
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
	shaderProgramObject_lightCube = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject_lightCube, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject_lightCube, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 

	glAttachShader(shaderProgramObject_lightCube, fragmentShaderObject); 

	// 3) tell to link shader objects to shader program objects 
	glLinkProgram(shaderProgramObject_lightCube); 

	// 4) check for link error log 
	status = 0; 
	infoLogLength = 0; 
	szInfoLog = 0; 
	glGetProgramiv(shaderProgramObject_lightCube, GL_LINK_STATUS, &status); 
	if(status == GL_FALSE) 
	{
		glGetProgramiv(shaderProgramObject_lightCube, GL_INFO_LOG_LENGTH, &infoLogLength); 
		if(infoLogLength > 0) 
		{
			szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar)); 
			if(szInfoLog != NULL) 
			{
				glGetProgramInfoLog(shaderProgramObject_lightCube, infoLogLength, NULL, szInfoLog); 
				fprintf(gpFile, "shader program object = %s\n", szInfoLog); 

				free(szInfoLog); 
				szInfoLog = NULL; 
			}
		}

		uninitialize(); 
	} 

	// ----- SENDING DATA INTO UNIFORM ---------- 
	mvpMatrixUniform_lightCube = glGetUniformLocation(shaderProgramObject_lightCube, "uMVPMatrix"); 
}

void initCube(void) 
{
		// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat cube_position[] = 
	{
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

	// CUBE 
	glGenVertexArrays(1, &vao_lightCube); // vao-vertex array object 
	glBindVertexArray(vao_lightCube); 
	
	// position  
	glGenBuffers(1, &vbo_position_lightCube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position_lightCube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_position), cube_position, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	// light 
	glGenBuffers(1, &vbo_normal_lightCube); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_normal_lightCube); 
		glBufferData(GL_ARRAY_BUFFER, sizeof(cube_normal), cube_normal, GL_STATIC_DRAW); 
		glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL); 
		glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL); 
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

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

void calculateTangentBitangent(
				const GLfloat position_array[], const GLfloat texcoord_array[], const unsigned int indices_array[], 
				GLfloat* tangent_array, GLfloat* bitangent_array
			)
{
	// function prototypes 
	void computeTangentBitangentForTriangle(Vertex* v0, Vertex* v1, Vertex* v3); 

	// code 
	int NR_TRIANGLES = sizeof(indices_array) / 3; 
	for(int triangleNumber = 0; triangleNumber < NR_TRIANGLES; ++triangleNumber) 
	{
		// get triangle position of current triangle using indices array 
		// indices_array[triangleNumber * 3 + x]*3 gives access to indices of xth array 
		// so indices_array[indices_array[triangleNumber * 3 + x]*3 + y] will give access to position of xth array 
		// similar with texcoords 
		vec3 pos1 = vec3(
									position_array[indices_array[triangleNumber*3 + 0]*3 + 0], 
									position_array[indices_array[triangleNumber*3 + 0]*3 + 1], 
									position_array[indices_array[triangleNumber*3 + 0]*3 + 2]
								);  
		vec3 pos2 = vec3(
									position_array[indices_array[triangleNumber*3 + 1]*3 + 0], 
									position_array[indices_array[triangleNumber*3 + 1]*3 + 1], 
									position_array[indices_array[triangleNumber*3 + 1]*3 + 2]
								) ; 
		vec3 pos3 = vec3(
									position_array[indices_array[triangleNumber*3 + 2]*3 + 0], 
									position_array[indices_array[triangleNumber*3 + 2]*3 + 1], 
									position_array[indices_array[triangleNumber*3 + 2]*3 + 2]
								) ; 

		// textures 
		vec2 uv1 = vec2(
									texcoord_array[indices_array[triangleNumber*3 + 0]*2 + 0], 
									texcoord_array[indices_array[triangleNumber*3 + 0]*2 + 1]
								);  
		vec2 uv2 = vec2(
									texcoord_array[indices_array[triangleNumber*3 + 1]*2 + 0], 
									texcoord_array[indices_array[triangleNumber*3 + 1]*2 + 1]
								); 
		vec2 uv3 = vec2(
									texcoord_array[indices_array[triangleNumber*3 + 2]*2 + 0], 
									texcoord_array[indices_array[triangleNumber*3 + 2]*2 + 1]
								); 

		// GLfloat current_triangle_texCoord[] = {
		// 															uv1[0], uv1[1], 
		// 															uv2[0], uv2[1], 
		// 															uv3[0], uv3[1] 
		// 														}; 
		// GLfloat current_triangle_position[] = {
		// 															pos1[0], pos1[1], pos1[2], 
		// 															pos2[0], pos2[1], pos2[2], 
		// 															pos3[0], pos3[1], pos3[2]
		// 														}; 

		Vertex v1, v2, v3; 
		v1.pos = pos1; v1.uv = uv1; 
		v2.pos = pos2; v2.uv = uv2; 
		v3.pos = pos3; v3.uv = uv3; 

		computeTangentBitangentForTriangle(&v1, &v2, &v3); 

		// fill tangents 
		// vertex1
		tangent_array[indices_array[triangleNumber*3 + 0]*3 + 0] = v1.tangent[0];  
		tangent_array[indices_array[triangleNumber*3 + 0]*3 + 1] = v1.tangent[1];  
		tangent_array[indices_array[triangleNumber*3 + 0]*3 + 2] = v1.tangent[2];  
		// vertex2
		tangent_array[indices_array[triangleNumber*3 + 1]*3 + 0] = v1.tangent[0];  
		tangent_array[indices_array[triangleNumber*3 + 1]*3 + 1] = v1.tangent[1];  
		tangent_array[indices_array[triangleNumber*3 + 1]*3 + 2] = v1.tangent[2];  
		// vertex3
		tangent_array[indices_array[triangleNumber*3 + 2]*3 + 0] = v1.tangent[0];  
		tangent_array[indices_array[triangleNumber*3 + 2]*3 + 1] = v1.tangent[1];  
		tangent_array[indices_array[triangleNumber*3 + 2]*3 + 2] = v1.tangent[2];  

		// fill bitangents 
		// vertex1
		bitangent_array[indices_array[triangleNumber*3 + 0]*3 + 0] = v1.bitangent[0];  
		bitangent_array[indices_array[triangleNumber*3 + 0]*3 + 1] = v1.bitangent[1];  
		bitangent_array[indices_array[triangleNumber*3 + 0]*3 + 2] = v1.bitangent[2];  
		// vertex2
		bitangent_array[indices_array[triangleNumber*3 + 1]*3 + 0] = v1.bitangent[0];  
		bitangent_array[indices_array[triangleNumber*3 + 1]*3 + 1] = v1.bitangent[1];  
		bitangent_array[indices_array[triangleNumber*3 + 1]*3 + 2] = v1.bitangent[2];  
		// vertex3
		bitangent_array[indices_array[triangleNumber*3 + 2]*3 + 0] = v1.bitangent[0];  
		bitangent_array[indices_array[triangleNumber*3 + 2]*3 + 1] = v1.bitangent[1];  
		bitangent_array[indices_array[triangleNumber*3 + 2]*3 + 2] = v1.bitangent[2];  
	} 

	// for(int i = 0; i < NR_FACES; ++i) 
	// {
	// 	for(int j = 0; j < 4; ++j) 
	// 	{
	// 		for(int k = 0; k < 3; ++k) 
	// 		{
	// 			fprintf(gpFile, "%.2f ", cube_tangent[j*3 + k]); 
	// 		} 
	// 		fprintf(gpFile, "\n"); 
	// 	}
	// 	fprintf(gpFile, "\n\n"); 

	// 	for(int j = 0; j < 4; ++j) 
	// 	{
	// 		for(int k = 0; k < 3; ++k) 
	// 		{
	// 			fprintf(gpFile, "%.2f ", cube_bitangent[j*3 + k]); 
	// 		} 
	// 		fprintf(gpFile, "\n"); 
	// 	}
	// 	fprintf(gpFile, "\n"); 
	// } 
}

void computeTangentBitangentForTriangle(Vertex* v0, Vertex* v1, Vertex* v2) {
    vec3 e1 = {v1->pos[0] - v0->pos[0], v1->pos[1] - v0->pos[1], v1->pos[2] - v0->pos[2]};
    vec3 e2 = {v2->pos[0] - v0->pos[0], v2->pos[1] - v0->pos[1], v2->pos[2] - v0->pos[2]};
    
    float uv1x = v1->uv[0] - v0->uv[0];
    float uv1y = v1->uv[1] - v0->uv[1];
    float uv2x = v2->uv[0] - v0->uv[0];
    float uv2y = v2->uv[1] - v0->uv[1];
    
    float r = 1.0f / (uv1x * uv2y - uv1y * uv2x);
    
    v0->tangent = vec3(
        (e1[0] * uv2y - e2[0] * uv1y) * r,
        (e1[1] * uv2y - e2[1] * uv1y) * r,
        (e1[2] * uv2y - e2[2] * uv1y) * r
	);
    v1->tangent = v0->tangent; 
	v2->tangent = v0->tangent; 

    v0->bitangent = vec3(
        (e2[0] * uv1x - e1[0] * uv2x) * r,
        (e2[1] * uv1x - e1[1] * uv2x) * r,
        (e2[2] * uv1x - e1[2] * uv2x) * r
	);
	v1->bitangent = v0->bitangent; 
	v2->bitangent = v0->bitangent; 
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
	// for(i = 0; i < numExtensions; ++i) 
	// {
	// 	fprintf(gpFile, "%s\n", glGetStringi(GL_EXTENSIONS, i)); 
	// } 
} 

void resize(int width, int height)
{
	// code
	// If height accidentally becomes 0 or less, then make it 1
	if(height <= 0)
	{
		height = 1;
	}

	// Set the View port
	glViewport(0, 0, (GLsizei)(width), (GLsizei)(height)); 

	perspectiveProjectionMatrix = vmath::perspective(
		45.0f, // fov 
		(GLfloat)width/(GLfloat)height, // aspect ratio 
		0.1f, // near 
		100.f // far  
	); 
}

void display(void)
{
	// code
	// Clear OpenGL buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	vec3 viewPosition = vec3(0.0f, 0.0f, 3.0f); 

	// use shader program object 
	glUseProgram(shaderProgramObject); 

	mat4 modelMatrix = mat4::identity(); 
	mat4 viewMatrix = mat4::identity(); 

	viewMatrix = vmath::lookat(
							viewPosition, 
							vec3(0.0, 0.0, 0.0), 
							vec3(0.0, 1.0, 0.0)
						); 

	mat4 translationMatrix = mat4::identity();  
	// translationMatrix = vmath::translate(0.0f, 0.0f, -3.5f); 
	
	mat4 scaleMatrix = mat4::identity(); 
	scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f); 

	mat4 rotationMatrix = mat4::identity(); 
	mat4 rotationMatrixX = mat4::identity(); 
	rotationMatrixX = vmath::rotate(angleCube, 1.0f, 0.0f, 0.0f);
	mat4 rotationMatrixY = mat4::identity(); 
	rotationMatrixY = vmath::rotate(angleCube, 0.0f, 1.0f, 0.0f);
	mat4 rotationMatrixZ = mat4::identity(); 
	rotationMatrixZ = vmath::rotate(angleCube, 0.0f, 0.0f, 1.0f);
	rotationMatrix = rotationMatrixX * rotationMatrixY * rotationMatrixZ; 

	modelMatrix = translationMatrix * scaleMatrix * rotationMatrix; 
	
	mat4 modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix; 
	
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix); 
	
	// if(bLight == TRUE) 
	// {
		glUniform3fv(laUniform, 1, lightAmbient); 
		glUniform3fv(ldUniform, 1, lightDiffuse); 
		glUniform3fv(lsUniform, 1, lightSpecular); 
		glUniform4fv(lightPositionUniform, 1, lightPosition); 
		glUniform4fv(viewPositionUniform, 1, viewPosition); 

		glUniform1i(lKeyPressUniform, 1); 
		if(bNormalMapping == TRUE) 
			glUniform1i(normalMapKeyPressUniform, 1); 
		else 
			glUniform1i(normalMapKeyPressUniform, 0); 
	// }
	// else 
	// {
	// 	glUniform1i(lKeyPressUniform, 0); 
	// }

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, wall_texture.id); 
	glUniform1i(diffuseSamplerUniform, 0); 

	glActiveTexture(GL_TEXTURE1); 
	glBindTexture(GL_TEXTURE_2D, wall_texture_normals.id); 
	glUniform1i(normalMapSamplerUniform, 1); 

	glBindVertexArray(vao_cube); 
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0); 
	glBindVertexArray(0); 

	glBindTexture(GL_TEXTURE_2D, 0); 

	// unuse shader program object  
	glUseProgram(0); 

	glUseProgram(shaderProgramObject_lightCube); 
	translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(lightPosition[0], lightPosition[1], lightPosition[2]); 
	scaleMatrix = mat4::identity(); 
	scaleMatrix = vmath::scale(0.2f, 0.2f, 0.2f); 
	modelMatrix = mat4::identity(); 
	modelMatrix = translationMatrix * scaleMatrix; 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix; 
	glUniformMatrix4fv(mvpMatrixUniform_lightCube, 1, GL_FALSE, modelViewProjectionMatrix);
	displayCube(); 
	glUseProgram(0); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void update(void)
{
	if(bAnimate) 
	{
		angleCube = angleCube - 0.025f;

		if (angleCube >= 360.0f)
		{
			angleCube = angleCube + 360.0f;
		}
	} 
}

void uninitialize(void)
{	
	// function declarations
	void toggleFullScreen(void);
	void deleteTexture(Texture* texture) ; 

	// code
	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// free textures 
	if(wall_texture.id) 
	{
		deleteTexture(&wall_texture);  
	}
	if(wall_texture_normals.id) 
	{
		deleteTexture(&wall_texture_normals); 
	} 

	// free vbo 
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

	// Detach, delete shader objects and delete shaderProgramObject 
	if(shaderProgramObject) 
	{
		glUseProgram(shaderProgramObject); 
		
		GLint numShaders; 
		glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(shaderProgramObject, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(shaderProgramObject);   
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

void deleteTexture(Texture* texture) 
{
	if(texture->id) 
	{
		glDeleteTextures(1, &texture->id); 
		texture->id = 0; 
	} 

	memset((void*)texture, 0, sizeof(Texture)); 
} 
