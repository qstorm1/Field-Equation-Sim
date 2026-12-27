#ifndef GLOABLVARIBLES_H
#define GLOABLVARIBLES_H

#include "Object/object3d.h"

//I moved world to GlobalVariables so I can use it in my other classes
inline std::vector<object3d*> world;



inline int maxID=0;


template <typename T>

/*
     * 0: other
     * 1: Run settings
     *      - Precision level
     *      - PN/PM levels
     *      - Matric
     *      - Precision of object input data
     *      - Units of time and distance
     * 2: Camera settings
     * 3: Render settings
     * 4: Size settings
*/
struct GlobalVariable
{
    int id;//the unique id attached to this variable
    char name;
    T value;
    int category;//the category assigned current categories:


    /*
     */
    explicit GlobalVariable(T value,int category)
    {
        id=maxID++;
        this.value=value;
        this.category=category;
        if (std::is_same_v<T,double>)
        {
            name='D';
        }else if (std::is_same_v<T,int>)
        {
            name='I';
        }else if (std::is_same_v<T,std::string>||std::is_same_v<T,char*>)
        {
            name='S';
        }else if (std::is_same_v<T,bool>)
        {
            name='B';
        }
        // else if (std::is_same_v<T,std::vector<char*>>)
        // {
        //     //dropdown menu TODO
        //     name='L';
        // }
        else if (std::is_same_v<T,float>)
        {
            //this isn't supposed to happen
            //TODO: remove once testing is done
            name='Q';
        }
        else
        {
            name='Q';//unknown
        }
    }
    std::string getString()
    {
        return id + name + value;
    }
    void setValue(std::string val)
    {
        switch (name){
            case 'D': value=std::stod(val); break;
            case 'I': value=std::stoi(val); break;
            case 'B': value = val[0] == '1'; break;
            //case 'L': value = ; break;
            default: value=val;
        }
    }


};

inline GlobalVariable zNear(0.1,3);
inline GlobalVariable zFar(100.0,3);
inline GlobalVariable fOV(90.0f*std::numbers::pi/180.0f//radiant's
    ,3);
inline GlobalVariable sensX(10.0,2);
inline GlobalVariable sensY(10.0,2);
inline GlobalVariable forwardMoveExcel(0.5,2);
inline GlobalVariable backwardMoveExcel(0.5,2);
inline GlobalVariable sideMoveExcel(0.5,2);
inline GlobalVariable yMoveExcel(0.5,2);
inline GlobalVariable camSpeed(1,2);

//inline GlobalVariable maxFPS(3.0,2);

inline GlobalVariable initWidth(800,3);
inline GlobalVariable initHeight(600,3);





//TODO
static void setOptimalSettings()
{

}


//variables that the user will likely never need to edit
struct GlobalVariables{
    //TODO: make settings menu to change the variables that may need changing
    static constexpr int initWidth = 800;
    static constexpr int initHeight = 600;

    inline static float cameraFOV=90.0f*std::numbers::pi/180.0f;//radiant's
    inline static float zNear=0.1;
    inline static float zFar=100;
    inline static float sensX=10;
    inline static float sensY=10;
    inline static float forwardMoveExcel=0.5;
    inline static float backwardMoveExcel=0.5;
    inline static float sideMoveExcel=0.5;
    inline static float yMoveExcel=0.5;
    inline static float camSpeed = 1;
    inline static float aspectRatio=static_cast<float>(initWidth)/static_cast<float>(initHeight);

    static void resetGlobalVariables()
    {
        cameraFOV=90;
        zNear=0.1;
        zFar=100;
        sensX=10;
        sensY=10;
        forwardMoveExcel=10;
        backwardMoveExcel=10;
        sideMoveExcel=10;
    }
};

#endif //GLOABLVARIBLES_H

