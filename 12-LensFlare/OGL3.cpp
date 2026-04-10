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

#define NUM_FLARES	8 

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
	AMC_ATTRIBUTE_TEXCOORD, // (1) 
}; 

typedef struct Texture
{
    unsigned int id;
    int width;
    int height;
    int components;
} Texture;

GLuint vao = 0;

// variables for texture 
GLuint vbo_position = 0; 
GLuint vbo_texCoord = 0;

GLuint mvpMatrixUniform = 0; 

mat4 perspectiveProjectionMatrix; 

// variables related to File I/O
char gszLogFileName[] = "Log.txt";
FILE *gpFile = NULL;

// Active Window related variables
BOOL gbActiveWindow = FALSE;

// Exit keypress related
BOOL gbEscapeKeyIsPressed = FALSE;

// (2) 
// variables for textures 
Texture texture_smiley; 
GLuint textureSamplerUniform = 0; 

// ===================================================================== 

class FlareTexture 
{
	private: 
		const char* textureImagePath; 
		Texture texture; 
		float scale; 
		vec2 screenPos; 

	public: 
		void initialize(const char* textureImagePath, float scale) 
		{
			Texture loadTexture(const char *fileName, BOOL bFlipImage); 

			this->textureImagePath = textureImagePath; 
			this->scale = scale; 
			this->texture = loadTexture(textureImagePath, FALSE); 
		} 

		void setScreenPos(vec2 newPos) 
		{
			this->screenPos = newPos; 
		} 

		GLuint getTexture() 
		{
			return texture.id; 
		} 

		float getScale() 
		{
			return scale; 
		} 

		vec2 getScreenPos() 
		{
			return screenPos; 
		} 
}; 

// ============================================= 

class FlareManager
{
	const vec2 CENTER_SCREEN = vec2(0.5, 0.5); 
	FlareTexture flareTextures[NUM_FLARES]; 
	float spacing; 

	public: 
		FlareManager(float spacing, FlareTexture flareTextures[NUM_FLARES]) 
		{
			this->spacing = spacing; 
			for(int i = 0; i < NUM_FLARES; ++i) 
				this->flareTextures[i] = flareTextures[i]; 
		} 

		void render(vec3 sunWorldPosition, mat4 viewMatrix, mat4 projectionMatrix) 
		{
			void renderFlare(GLuint textureID, float brightness); 

			// code 
			vec2 sunCoords = convertToScreenSpace(sunWorldPosition, viewMatrix, projectionMatrix); 
			if(sunCoords == vec2(1.5, 1.5)) 
				return;  
			
			vec2 sunToCenter = vec2(CENTER_SCREEN - sunCoords); 
			float brightness = 1 - (calcLength(sunToCenter) / 0.6f); 
			if(brightness > 0) 
			{
				calcFlarePositions(sunToCenter, sunCoords); 
				for(int i = 0; i < NUM_FLARES; ++i) 
				{
					renderFlare(flareTextures[i].getTexture(), brightness); 
				}
			} 

			// render flares 
		} 

		float calcLength(vec2 vector) 
		{
			return sqrt(pow(vector[0], 2) + pow(vector[1], 2)); 
		} 

		vec2 convertToScreenSpace(vec3 worldPos, mat4 viewMatrix, mat4 projectionMatrix) 
		{
			vec4 coords = vec4(worldPos[0], worldPos[1], worldPos[2], 1.0f); 
			coords = coords * viewMatrix; 
			coords = coords * projectionMatrix; 
			if(coords[3] <= 0.0) 
				return (vec2(1.5, 1.5)); 
			float x = (coords[0] / coords[3] + 1) / 2.0f; 
			float y = -((coords[1] / coords[3] + 1) / 2.0f); 

			return (vec2(x, y)); 
		} 

		void calcFlarePositions(vec2 sunToCenter, vec2 sunCoords) 
		{
			for(int i = 0; i < sizeof(flareTextures)/sizeof(flareTextures[0]); ++i) 
			{
				vec2 direction = vec2(sunToCenter); 
				sunToCenter = sunToCenter * (i*spacing); 
				vec2 flarePos = vec2(sunCoords + direction); 
				flareTextures[i].setScreenPos(flarePos); 
			} 
		} 
}; 

FlareTexture flare1; 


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

int initialize(void)
{
	// function declarations 
	void resize(int, int);
	void uninitialize(void); 
	Texture loadTexture(const char *fileName, BOOL bFlipImage); 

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
	
	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCode = 
	// (3) 
	"#version 460 core\n" \
	"in vec4 aPosition;\n" \
	"in vec2 aTexCoord;\n" \
	"out vec2 out_TexCoord;\n" \
	"uniform mat4 uMVPMatrix;\n" \
	"void main(void) \n" \
	"{\n" \
	"gl_Position = uMVPMatrix * aPosition;\n" \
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
	"in vec2 out_TexCoord;\n" \
	"uniform sampler2D uTextureSampler;"
	"out vec4 FragColor;" \
	"void main(void)\n" \
	"{\n" \
	"FragColor = texture(uTextureSampler, out_TexCoord);\n" \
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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); // address fixation 
	// (5) 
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
	mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix"); 
	textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler"); 
	
	// provide vertex position, color, normal, texCoord, etc... 
	const GLfloat rectangle_position[] = 
	{
		0.5f, 0.5f, 0.0f, 	1.0f, 1.0f, 
		-0.5f, 0.5f, 0.0f, 	0.0f, 1.0f, 
		-0.5f, -0.5f, 0.0f,	0.0f, 0.0f, 
		0.5f, -0.5f, 0.0f,	1.0f, 0.0f
	}; 

	// RECTANGLE 
	glGenVertexArrays(1, &vao); 
	glBindVertexArray(vao); 
	
	// position  
	glGenBuffers(1, &vbo_position); 
	glBindBuffer(GL_ARRAY_BUFFER, vbo_position); 
	glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_position), rectangle_position, GL_STATIC_DRAW); 

	glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(0*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION); 
	
	glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float))); 
	glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD); 
	
	glBindBuffer(GL_ARRAY_BUFFER, 0); 

	glBindVertexArray(0); 

	// depth related code 
	glClearDepth(1.0f); 
	glEnable(GL_DEPTH_TEST); 
	glDepthFunc(GL_LEQUAL); 

	// Instruct OpenGl to choose the colour to clear the screen 
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	flare1.initialize("textures\\sun.png", 1.0); 

	// load textures 
	texture_smiley = loadTexture("textures\\tex1.png", FALSE); 

	perspectiveProjectionMatrix = mat4::identity(); 

	// Warmup resize
	resize(WIN_WIDTH, WIN_HEIGHT);
		
	return (0);
}

Texture loadTexture(const char *fileName, BOOL bFlipImage)
{
	// function declarations
	void uninitialize(void); 

    // local variables
    Texture texture;
    unsigned char *pData = NULL;

    stbi_set_flip_vertically_on_load((bFlipImage == TRUE) ? 1 : 0);

    pData = stbi_load(fileName, &texture.width, &texture.height, &texture.components, 0);
    if (pData == NULL)
    {
        fprintf(gpFile, "load texture failed to load %s\n", fileName);
        uninitialize();
        exit(EXIT_FAILURE);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &texture.id);
    glBindTexture(GL_TEXTURE_2D, texture.id);
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        GLenum format;
        switch (texture.components) 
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
        glTexImage2D(GL_TEXTURE_2D, 0, format, texture.width, texture.height, 0, format, GL_UNSIGNED_BYTE, pData);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(pData);
    pData = NULL;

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
	

	// ------------ PYRAMID ------------- 
	// transformation 
	mat4 modelViewMatrix = mat4::identity(); 
	
	mat4 translationMatrix = mat4::identity(); 
	translationMatrix = vmath::translate(0.0f, 0.0f, -6.0f);

	modelViewMatrix = translationMatrix; // order is very important 

	mat4 modelViewProjectionMatrix = mat4::identity(); 
	modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;  
	
	glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);  

	// Swap the buffers
	SwapBuffers(ghdc);
}

void renderFlare(GLuint textureID, float brightness) 
{
	// for texture 
	glUseProgram(shaderProgramObject); 

	glActiveTexture(GL_TEXTURE0); 
	glBindTexture(GL_TEXTURE_2D, textureID); 
	glUniform1i(textureSamplerUniform, 0); 

	glEnable(GL_BLEND); 
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); 

	glBindVertexArray(vao); 
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4); 
	glBindVertexArray(0); 

	glDisable(GL_BLEND); 
	glBindTexture(GL_TEXTURE_2D, 0); 

	glUseProgram(0); 
} 

void update(void)
{
	// code
}

void uninitialize(void)
{
	
	// function declarations
	void toggleFullScreen(void);

	// code

	// If iser is exiting FullScreen, then restore screen/window
	if ( gbFullScreen == TRUE)
	{
		toggleFullScreen();
	}
	gbFullScreen = FALSE;

	// free textures 
	if(texture_smiley.id) 
	{
		glDeleteTextures(1, &texture_smiley.id); 
		texture_smiley.id = 0;  
	}

	// free vbo 
	if(vbo_texCoord) 
	{
		glDeleteBuffers(1, &vbo_texCoord); 
		vbo_texCoord = 0; 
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
