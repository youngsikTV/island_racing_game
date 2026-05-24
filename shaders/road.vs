#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in mat4 instanceMatrix;

out vec2 TexCoords;

uniform mat4 view;
uniform mat4 projection;

void main() {
    TexCoords = aTexCoords * vec2(1.0, 2.0); 
    
    // 조립할 필요 없이 인스턴스 행렬을 바로 곱해 정점 위치 계산!
    gl_Position = projection * view * instanceMatrix * vec4(aPos, 1.0);
}