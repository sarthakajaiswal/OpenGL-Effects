void uninitializeTexture(Texture* pTexture) 
{
	Texture tex = *pTexture; 
	if(tex.id != 0) 
	{
		glDeleteTextures(1, &tex.id); 
		tex.id = 0; 
	}
	memset(pTexture, 0, sizeof(Texture)); 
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
	// free vbo 
	if(ebo_cube) 
	{
		glDeleteBuffers(1, &ebo_cube); 
		ebo_cube = 0; 
	}
	if(vbo_cube) 
	{
		glDeleteBuffers(1, &vbo_cube); 
		vbo_cube = 0; 
	}

	// free vao 
	if(vbo_cube) 
	{
		glDeleteVertexArrays(1, &vbo_cube); 
		vbo_cube = 0; 
	}
} 

void uninitializeProgram(GLuint* pProgram) 
{
	GLuint program = *pProgram; 

	if(program) 
	{
		glUseProgram(program); 
		
		GLint numShaders; 
		glGetProgramiv(program, GL_ATTACHED_SHADERS, &numShaders); 
		if(numShaders > 0) 
		{
			GLuint* pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint)); 
			if(pShaders != NULL) 
			{
				glGetAttachedShaders(program, numShaders, NULL, pShaders);
				
				for(GLint i = 0; i < numShaders; ++i) 
				{
					glDetachShader(program, pShaders[i]); 
					glDeleteShader(pShaders[i]); 
					pShaders[i] = 0; 
				}

				free(pShaders); 
				pShaders = 0; 
			}
		}

		glUseProgram(0); 
		glDeleteProgram(program);   

		*pProgram = 0; 
	}
}  


void initParallaxMappingProgram(void) 
{
	// function prototypes 
	void uninitialize(void); 
	Texture loadTexture(const char* pathToImage, BOOL bFlipImage); 

	// ================= vertex shader ======================= 
	// 1) Write the shader source code 
	const GLchar* vertexShaderSourceCodePerFragmentLight = 
	"#version 460 core\n" \
	
	"in vec4 aPosition;\n" \
	"in vec3 aNormal;\n" \
	"in vec2 aTexCoord;\n" \
	"in vec3 aTangent;\n" \
	
	"out vec3 out_viewerVector;\n" \
	"out vec3 out_lightDirection[3];\n" \
	"out vec2 out_texCoord;\n" \
	"out vec3 out_normal;\n" \
	
	"uniform mat4 uModelMatrix;\n" \
	"uniform mat4 uViewMatrix;\n" \
	"uniform mat4 uProjectionMatrix;\n" \
	"uniform int uParallaxKeyIsPressed;\n" \

	"uniform vec4 uLightPosition[3];\n" \
	
	"void main(void) \n" \
	"{\n" \
		"gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition;\n" \
		
		"vec4 eyeCoordinates = uViewMatrix * uModelMatrix * aPosition;\n" \
		"mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n" \
		"vec3 transformedNormals = normalMatrix * aNormal;\n" \
		"out_viewerVector = -eyeCoordinates.xyz;\n" \

		"mat3 toTangentSpace;\n" \
		"if(uParallaxKeyIsPressed == 1)\n" \
		"{\n" \
			"vec3 norm = normalize(transformedNormals);\n" \
			"vec3 tang = normalize((normalMatrix * aTangent).xyz);\n" \
			"vec3 bitang = normalize(cross(norm, tang));\n" \

			"toTangentSpace = mat3(\n" \
			"	tang.x, bitang.x, norm.x, \n" \
			"	tang.y, bitang.y, norm.y, \n" \
			"	tang.z, bitang.z, norm.z \n" \
			");\n" \

			// as normal from normal map is in tangent space 
			// convert camera also into tangent space (use toTangentSpace matrix for this)

			"out_viewerVector = toTangentSpace * out_viewerVector;\n" \
		"}\n" \

		"for(int i = 0; i < 3; ++i)\n" \
		"{\n" \
			"out_lightDirection[i] = vec3(uLightPosition[i] - eyeCoordinates);\n" \
			"if(uParallaxKeyIsPressed == 1)\n" \
			"{\n" \
			"	out_lightDirection[i] = toTangentSpace * out_lightDirection[i];\n" \
			"}\n" \
		"}\n" \

		"out_texCoord = aTexCoord;\n" \
		"out_normal = transformedNormals;\n" \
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

	"in vec3 out_viewerVector;\n" \
	"in vec3 out_lightDirection[3];\n" \
	"in vec2 out_texCoord;\n" \
	"in vec3 out_normal;\n" \
	
	"uniform vec3 uLa[3];\n" \
	"uniform vec3 uLd[3];\n" \
	"uniform vec3 uLs[3];\n" \
	
	"uniform vec3 uKa;\n" \
	"uniform vec3 uKd;\n" \
	"uniform vec3 uKs;\n" \
	"uniform float uMaterialShininess;\n" \
	
	"uniform int uParallaxKeyIsPressed;\n" \

	"uniform sampler2D uTextureSampler;\n" \
	"uniform sampler2D uNormalMapSampler;\n" \
	"uniform sampler2D uDepthMapSampler;\n" \
	
	"out vec4 FragColor;"
	
	"void main(void)\n" \
	"{\n" \
		"vec4 materialColor = texture(uTextureSampler, out_texCoord);\n" \
		"vec3 normal = out_normal;\n" \
		"vec4 depth = texture(uDepthMapSampler, out_texCoord);\n" \
		
		"if(uParallaxKeyIsPressed == 1)\n" \
		"{\n" \
		"	normal = normalize(2.0 * texture(uNormalMapSampler, out_texCoord).rgb - 1.0);\n" \
		"}\n" \

		"vec3 phong_ADS_light = vec3(0.0f, 0.0f, 0.0f);\n" \

		"vec3 normalizedNormals = normalize(normal);\n" \
		"vec3 normalizedViewerVector = normalize(out_viewerVector);\n" \
		
		"vec3 normalizedLightDirection[3];\n" \
		"vec3 ambientLight[3];\n" \
		"vec3 diffuseLight[3];\n" \
		"vec3 reflectionVector[3];\n" \
		"vec3 specularLight[3];\n" \

		"for(int i = 0; i < 3; ++i)\n" \
		"{\n" \
			"normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n" \
			"ambientLight[i] = uLa[i] * uKa * materialColor.rgb;\n" \
			"diffuseLight[i] = uLd[i] * uKd * materialColor.rgb * max(dot(normalizedLightDirection[i], normalizedNormals), 0.0);\n" \
			"reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedNormals);\n" \
			"specularLight[i] = uLs[i] * uKs * materialColor.rgb * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0), uMaterialShininess);\n" \

			"phong_ADS_light = phong_ADS_light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n" \
		"}\n" \

		"FragColor = vec4(phong_ADS_light, 1.0f);\n" \
		"FragColor = depth;\n" \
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
	shaderProgramObject = glCreateProgram(); 

	// 2) attch shaders to this shader program object 
	glAttachShader(shaderProgramObject, vertexShaderObject); 

	// bind shader attribute at certain index in shader to save index in host program 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition"); 
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
	glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TANGENT, "aTangent");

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
	modelMatrixUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uModelMatrix"); 
	viewMatrixUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uViewMatrix"); 
	projectionMatrixUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix"); 
	
	// light0 
	laUniform_parallaxMapping[0] = glGetUniformLocation(shaderProgramObject, "uLa[0]"); 
	ldUniform_parallaxMapping[0] = glGetUniformLocation(shaderProgramObject, "uLd[0]"); 
	lsUniform_parallaxMapping[0] = glGetUniformLocation(shaderProgramObject, "uLs[0]");
	lightPositionUniform_parallaxMapping[0] = glGetUniformLocation(shaderProgramObject, "uLightPosition[0]");
	// light1 
	laUniform_parallaxMapping[1] = glGetUniformLocation(shaderProgramObject, "uLa[1]"); 
	ldUniform_parallaxMapping[1] = glGetUniformLocation(shaderProgramObject, "uLd[1]"); 
	lsUniform_parallaxMapping[1] = glGetUniformLocation(shaderProgramObject, "uLs[1]");
	lightPositionUniform_parallaxMapping[1] = glGetUniformLocation(shaderProgramObject, "uLightPosition[1]"); 
	// light2 
	laUniform_parallaxMapping[2] = glGetUniformLocation(shaderProgramObject, "uLa[2]"); 
	ldUniform_parallaxMapping[2] = glGetUniformLocation(shaderProgramObject, "uLd[2]"); 
	lsUniform_parallaxMapping[2] = glGetUniformLocation(shaderProgramObject, "uLs[2]");
	lightPositionUniform_parallaxMapping[2] = glGetUniformLocation(shaderProgramObject, "uLightPosition[2]");

	kaUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uKa"); 
	kdUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uKd"); 
	ksUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uKs");
	materialShininessUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uMaterialShininess"); 

	parallaxToggleKeyPressUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uParallaxKeyIsPressed"); 

	textureSamplerUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uTextureSampler"); 
	normalMapSamplerUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uNormalMapSampler"); 
	depthMapSamplerUniform_parallaxMapping = glGetUniformLocation(shaderProgramObject, "uDepthMapSampler"); 

	// init textures 
	texture_wall = loadTexture("wall.png", FALSE); 
	texture_wall_normals = loadTexture("wall_normals.png", FALSE); 
	texture_wall_depth = loadTexture("wall_depth.png", FALSE); 
} 
