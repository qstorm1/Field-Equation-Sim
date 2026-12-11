//
// Created by anahita on 10/31/26.
//




#ifndef SHADER_H
#define SHADER_H

class shader{
public:
    int shaderProgram,vertex,fragment;
    shader(const char*, const char*);
    ~shader();

    //const means read-only
    void use() const;
    GLint getUniform(const char* uniformName) const;


};



#endif //SHADER_H
