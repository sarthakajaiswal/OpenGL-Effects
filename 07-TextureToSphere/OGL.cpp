// Win32 headers
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

// Custom heander files
#include "OGL.h"

// OpenGL header files
#include <gl/glew.h> 	// this header file must be included before gl/GL.h 
#include <gl/GL.h> 

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// used for Matrix and Transformation related mathematics 
// in vulkan, glm library is used for this purpose. | glm-> graphics library mathematics 
#include "vmath.h"  // v -> vermilion | framework used by RedBook" 
using namespace vmath; 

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
	AMC_ATTRIBUTE_TEXCOORD, 
	AMC_ATTRIBUTE_ELEMENT
}; 

GLuint vao = 0; 
GLuint vbo_position = 0; 
GLuint vbo_normal = 0; 
GLuint vbo_texCoord = 0; 
GLuint vbo_element = 0; 

GLuint modelMatrixUniform = 0; 
GLuint viewMatrixUniform = 0; 
GLuint projectionMatrixUniform = 0; 
GLuint lightPositionUniform = 0; 
GLuint textureSamplerUniformDay = 0; 
GLuint textureSamplerUniformNight = 0; 
GLuint textureSamplerUniformCloud = 0; 

mat4 perspectiveProjectionMatrix; // mat4 is in vmath.h | vmath::mat4 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// sphere related variables 
struct floatVector 
{
	float* data; 
	int size; 
}; 
struct insignedShortVector
{
	unsigned short* data; 
	int size; 
}; 

floatVector* sphere_vertices = NULL;
floatVector* sphere_normals = NULL;
floatVector* sphere_textures = NULL;
insignedShortVector* sphere_elements = NULL;
int gNumElements, gNumVertices; 

// texture related variables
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

Texture textureEarthDay; 
Texture textureEarthNight; 
Texture textureEarthClouds; 

vec4 lightPosition = vec4(5.0f, 1.0f, -5.0f, 1.0f); 

// animation related variables 
GLfloat earthRotateAngle = 0.0f; 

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

				/*
				SWP_NOZORDER(SWP - Set Window Postion) -> do not set Z order, we have set to top using HWND_TOP

				SWP_FRAMECHANGED sends a message internally calls WM_NCCALSIZE(Window Message Non Client Area Calculate Sizes)
					Client Area is the window part between borders & caption bar. Non-Client Area is the caption bar containing system menu & min/max boxes.
				*/
			}
		}

		ShowCursor(FALSE); // Optional step : If upon Full Screen, should the cursor be displayed
	}
	else
	{
		SetWindowPlacement(ghwnd, &wpPrev);
		SetWindowLong(ghwnd, GWL_STYLE, dwstyle | WS_OVERLAPPED); // '|' adds style , '~' removes style
		SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);
		/*
		SWP_NOMOVE - Do not move as SetWindowPlacement as already set the position
		SWP_NOSIZE - Do not resize
		SWP_NOOWNERZORDER - Do not let Owner make changes
		*/

		ShowCursor(TRUE);
	}
}

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void printGLInfo(void); 
	void uninitialize(void); 
	Texture loadTexture(const char* pathToImage, BOOL bFlipImage);  
	struct floatVector* create_vector_float(void); 
	void push_back_float(struct floatVector* p_vec, float new_data); 
	void show_vector_float(struct floatVector* p_vec, const char* msg); 
	struct insignedShortVector* create_vector_unsignedShort(void); 
	void push_back_unsignedShort(struct insignedShortVector* p_vec, unsigned short new_data); 
	void show_vector_unsignedShort(struct insignedShortVector* p_vec, const char* msg); 
	void generateSphereVertexAttributes(float radius, float noOfSectors, float noOfStacks, floatVector* vertices, floatVector* normals, floatVector* texcoords, insignedShortVector* indices); 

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
	
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	"#version 460 core\n" \
	
    "in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" 
	"in vec2 aTexCoord;\n" \

    "out float out_diffuse;\n" 
	"out vec3 out_specular;\n" 
	"out vec2 out_texCoord;\n" 
	
	"uniform vec4 uLightPosition;\n" \
	"uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \

	"void main(void) \n" \
	"{\n" \
		"vec4 eyeCoordinates = uViewMatrix * uModelMatrix * aPosition;\n" \
		"mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n" \
		"vec3 transformedNormal = normalize(normalMatrix * aNormal);\n" \
		"vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates));\n" \
		"vec3 reflectionVector = reflect(-lightDirection, transformedNormal);\n" \
		"vec3 viewerVector = normalize(-eyeCoordinates.xyz);\n" \

		"float spec = clamp(dot(reflectionVector, viewerVector), 0.0, 1.0);\n" \
		"spec = pow(spec, 8.0);\n" \
		
		"out_specular = vec3(spec) * vec3(1.0, 0.941, 0.898) * 0.3;\n" \
		"out_diffuse  = max(dot(lightDirection, transformedNormal), 0.0);\n" \
		"out_texCoord = aTexCoord;\n" \

		"gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \
	"}\n"; 

	// 2) Create the shader object  
	GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER); 

	// 3) Give shader source code to shader object 
	glShaderSource(vertexShaderObject, 1, (const GLchar**)&vertexShaderSourceCode, NULL); 

	// 4) Compile the shader programmatically 
	glCompileShader(vertexShaderObject); 

	// 5) Do shader compilation error checking 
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

	"uniform sampler2D uEarthDaySampler;\n" \
	"uniform sampler2D uEarthNightSampler;\n" \
	"uniform sampler2D uEarthCloudGlossSampler; \n" \

	"in float out_diffuse;\n" \
	"in vec3 out_specular;\n" \
	"in vec2 out_texCoord;\n" \
	
	"out vec4 FragColor;\n" \

	"void main()\n" \
	"{\n" \
		"vec2 clouds    = texture2D(uEarthCloudGlossSampler, out_texCoord).rg;\n" \
		"vec3 daytime   = (texture2D(uEarthDaySampler, out_texCoord).rgb * out_diffuse + out_specular * clouds.g) * (1.0 - clouds.r) + clouds.r * out_diffuse;\n" \
		"vec3 nighttime = texture2D(uEarthNightSampler, out_texCoord).rgb * (1.0 - clouds.r) * 2.0;\n" \
		"vec3 color = daytime;\n" \

		"if (out_diffuse < 0.1)\n" \
		"	color = mix(nighttime, daytime, (out_diffuse + 0.1) * 5.0);\n" \
		
		"FragColor = vec4(color, 1.0);\n" \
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

	// ================================= create, attach, link shader program object =========================== 
	// 1) Create shader program object 
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord"); 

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
	// get the required uniform location from shader 
	modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix"); 
	viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uViewMatrix"); 
	projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix"); 
	lightPositionUniform = glGetUniformLocation(shaderProgramObject, "uLightPosition"); 
	
	textureSamplerUniformDay = glGetUniformLocation(shaderProgramObject, "uEarthDaySampler");
	textureSamplerUniformNight = glGetUniformLocation(shaderProgramObject, "uEarthNightSampler");
	textureSamplerUniformCloud = glGetUniformLocation(shaderProgramObject, "uEarthCloudGlossSampler");
	
	sphere_vertices = create_vector_float(); 
	sphere_normals = create_vector_float(); 
	sphere_textures = create_vector_float(); 
	sphere_elements = create_vector_unsignedShort(); 

	generateSphereVertexAttributes(1.0f, 20, 20, sphere_vertices, sphere_normals, sphere_textures, sphere_elements); 
    gNumVertices = sphere_vertices->size;
    gNumElements = sphere_elements->size;

	// vertex array object for arrays of vertex attributes 
	glGenVertexArrays(1, &vao); // vao-vertex array object 
	glBindVertexArray(vao); 
	
	// position 
	glGenBuffers(1, &vbo_position);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    glBufferData(GL_ARRAY_BUFFER, (sizeof(float) * (sphere_vertices->size)), sphere_vertices->data, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // normal vbo
    glGenBuffers(1, &vbo_normal);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
    glBufferData(GL_ARRAY_BUFFER, (sizeof(float) * (sphere_normals->size)), sphere_normals->data, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

	// texCoord
	glGenBuffers(1, &vbo_texCoord);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_texCoord);
    glBufferData(GL_ARRAY_BUFFER, (sizeof(float) * (sphere_textures->size)), sphere_textures->data, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &vbo_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned short) * sphere_elements->size, sphere_elements->data, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	glBindVertexArray(0); 

	fprintf(gpFile, "sphere_elements size = %zu\n", (sizeof(float) * (sphere_elements->size))); 


	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	textureEarthDay = loadTexture("dayEarth.png", FALSE); 
	if(textureEarthDay.id == 0)
	{
		fprintf(gpFile, "%s: failed to load day earth texture\n", __FILE__); 
		return (-7); 
	}  
	
	textureEarthNight = loadTexture("nightEarth.png", FALSE); 
	if(textureEarthNight.id == 0)
	{
		fprintf(gpFile, "%s: failed to load night earth texture\n", __FILE__); 
		return (-8); 
	}  

	textureEarthClouds = loadTexture("cloudEarth.png", FALSE); 
	if(textureEarthClouds.id == 0)
	{
		fprintf(gpFile, "%s: failed to load cloud earth texture\n", __FILE__); 
		return (-9); 
	}  

	perspectiveProjectionMatrix = mat4::identity(); /* analogous to glLoadIndentity() in FFP */

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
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
	/*
		Name of extensions will be displayed in log file 
		This extensions start with 
		APPLE_ -> apple dware tayar keleli OpenGL madhli extenstions 
		ATI_ 
		ARB_ 
		EXT_ 
		IOS_  
		OSX_ 
	*/
	for(i = 0; i < numExtensions; ++i) 
	{
		fprintf(gpFile, "%s\n", glGetStringi(GL_EXTENSIONS, i)); 
	} 
} 

void generateSphereVertexAttributes(float radius, float noOfSectors, float noOfStacks, floatVector* vertices, floatVector* normals, floatVector* texcoords, insignedShortVector* indices)
{
	void push_back_float(struct floatVector* p_vec, float new_data); 
	void push_back_unsignedShort(struct insignedShortVector* p_vec, unsigned short new_data); 

	// variables declarations
	float sectorStep = 2 * M_PI / noOfSectors;	// sector angle is from 0 to 360
	float stackStep = M_PI / noOfStacks;		// stack angle is from 90 (top) to -90 (bottom)
	float stackAngle, sectorAngle;
	float x, y, z, xy;	// vertices				
	float nx, ny, nz;	// normals
	float lengthInv = 1.0f / radius;
	float s, t;	// texcoords

	// code
	for (int i = 0; i <= noOfStacks; ++i)
	{
		stackAngle = M_PI / 2 - i * stackStep;
		xy = radius * cosf(stackAngle);					// radius * cos(phi)
		z = radius * sinf(stackAngle);					// radius * sin(phi) 

		for (int j = 0; j <= noOfSectors; ++j)
		{
			sectorAngle = j * sectorStep;

			// vertices x, y, z
			x = xy * cosf(sectorAngle);					// radius * cos(phi) * cos(theta)
			y = xy * sinf(sectorAngle);					// radius * cos(phi) * sin(theta)
			push_back_float(vertices, x);
			push_back_float(vertices, y);
			push_back_float(vertices, z);

			// vertex normals
			nx = x * lengthInv;
			ny = y * lengthInv;
			nz = z * lengthInv;
			push_back_float(normals, nx);
			push_back_float(normals, ny);
			push_back_float(normals, nz);

			// texcoords
			s = (float)j / noOfSectors;
			t = (float)i / noOfStacks;
			push_back_float(texcoords, s);
			push_back_float(texcoords, t);
		}
	}

	// To get the indicies as per stacks and sectors
	int k1, k2;
	for (int i = 0; i < noOfStacks; i++)
	{
		k1 = i * (noOfSectors + 1);
		k2 = k1 + noOfSectors + 1;

		for (int j = 0; j < noOfSectors; j++, k1++, k2++)
		{
			// k1 => k2 => k1+1
			if (i != 0)
			{
				push_back_unsignedShort(indices, k1);
				push_back_unsignedShort(indices, k2);
				push_back_unsignedShort(indices, k1 + 1);
			}

			// k1+1 => k2 => k2+1
			if (i != (noOfStacks - 1))
			{
				push_back_unsignedShort(indices, k1 + 1);
				push_back_unsignedShort(indices, k2);
				push_back_unsignedShort(indices, k2 + 1);
			}

		}
	}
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

	// use shader program object 
	glUseProgram(shaderProgramObject); 

	mat4 modelMatrix = vmath::mat4::identity(); 
	
	vmath::mat4 translationMatrix = vmath::mat4::identity(); 
	translationMatrix = vmath::translate(0.0f, 0.0f, -5.0f); 

	vmath::mat4 rotationMatrix = vmath::mat4::identity(); 
	vmath::mat4 rotationMatrixX = vmath::mat4::identity(); 
	vmath::mat4 rotationMatrixY = vmath::mat4::identity(); 
	rotationMatrixX = vmath::rotate(23.5f, 0.0f, 0.0f, 1.0f); 
	rotationMatrixY = vmath::rotate(earthRotateAngle, 0.0f, 1.0f, 0.0f); 
	rotationMatrix = rotationMatrixX * rotationMatrixY; 

	modelMatrix = translationMatrix * rotationMatrix; 
	mat4 viewMatrix = vmath::mat4::identity(); 

	// send this values into uniforms  
	glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix); 
	glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix); 
	glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix); 
	glUniform4fv(lightPositionUniform, 1, lightPosition);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, textureEarthDay.id);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, textureEarthNight.id);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, textureEarthClouds.id);
	glUniform1i(textureSamplerUniformDay, 0);
	glUniform1i(textureSamplerUniformNight, 1);
	glUniform1i(textureSamplerUniformCloud, 2);
	
	// bind with vao 
	glBindVertexArray(vao); // cassett chalu krne 
	
	// draw the vertex arrays 
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo_element); 
	glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0); 

	glBindVertexArray(0); 

	// unuse shader program object  
	glUseProgram(0); 

	// Swap the buffers
	SwapBuffers(ghdc);
}

void update(void)
{
	// code
	earthRotateAngle += 0.02f; 
	if(earthRotateAngle >= 360.0f) 
		earthRotateAngle -= 360.0f; 
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);
	void deleteTexture(Texture* texture); 

	// code

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// delete textures 
	deleteTexture(&textureEarthClouds); 
	deleteTexture(&textureEarthNight); 
	deleteTexture(&textureEarthDay); 

	// free vbo 
	if(vbo_element) 
	{
		glDeleteBuffers(1, &vbo_element); 
		vbo_element = 0; 
	}
	if(vbo_normal) 
	{
		glDeleteBuffers(1, &vbo_normal); 
		vbo_normal = 0; 
	}
	if(vbo_position) 
	{
		glDeleteBuffers(1, &vbo_position); 
		vbo_position = 0; 
	}

	// free vao 
	if(vao) 
	{
		glDeleteVertexArrays(1, &vao); 
		vao = 0; 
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

// vector implementation 
struct floatVector* create_vector_float(void) 
{
	struct floatVector* p_vec = NULL; 

	p_vec = (struct floatVector*)malloc(sizeof(struct floatVector)); 
	if(NULL == p_vec) 
	{
		fprintf(gpFile, "create_vector_float():malloc():fatal: out of memory\n"); 
		exit(EXIT_FAILURE); 
	} 
	p_vec->data = NULL; 
	p_vec->size = 0; 

	return (p_vec); 
} 

void push_back_float(struct floatVector* p_vec, float new_data) 
{
	assert(p_vec != NULL); 

	p_vec->data = (float*)realloc(p_vec->data, (p_vec->size+1) * sizeof(float)); 
	if(NULL == p_vec->data) 
	{
		fprintf(gpFile, "create_vector_float():fatal: out of memory\n"); 
		exit(EXIT_FAILURE); 
	} 
	p_vec->size += 1; 

	p_vec->data[p_vec->size-1] = new_data; 
} 

void show_vector_float(struct floatVector* p_vec, const char* msg) 
{
	if(msg) 
		fprintf(gpFile, "%s\n", msg); 

	int i = 0; 
	while(i < p_vec->size) 
	{
		fprintf(gpFile, "%.2f ", p_vec->data[i]); 
		i = i + 1; 
	}  
	fprintf(gpFile, "\n"); 
} 

struct insignedShortVector* create_vector_unsignedShort(void) 
{
	struct insignedShortVector* p_vec = NULL; 

	p_vec = (struct insignedShortVector*)malloc(sizeof(struct insignedShortVector)); 
	if(NULL == p_vec) 
	{
		fprintf(gpFile, "create_vector_unsignedShort():malloc():fatal: out of memory\n"); 
		exit(EXIT_FAILURE); 
	} 
	p_vec->data = NULL; 
	p_vec->size = 0; 

	return (p_vec); 
} 

void push_back_unsignedShort(struct insignedShortVector* p_vec, unsigned short new_data) 
{
	assert(p_vec != NULL); 

	p_vec->data = (unsigned short*)realloc(p_vec->data, (p_vec->size+1) * sizeof(unsigned short)); 
	if(NULL == p_vec->data) 
	{
		fprintf(gpFile, "create_vector_unsignedShort():fatal: out of memory\n"); 
		exit(EXIT_FAILURE); 
	} 
	p_vec->size += 1; 

	p_vec->data[p_vec->size-1] = new_data; 
} 

void show_vector_unsignedShort(struct insignedShortVector* p_vec, const char* msg) 
{
	if(msg) 
		fprintf(gpFile, "%s\n", msg); 

	int i = 0; 
	while(i < p_vec->size) 
	{
		fprintf(gpFile, "%hd ", p_vec->data[i]); 
		i = i + 1; 
	}  
	fprintf(gpFile, "\n"); 
} 
