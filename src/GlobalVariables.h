#pragma once

#include "Object/object3d.h"

//I moved world to GlobalVariables so I can use it in my other classes
inline std::vector<object3d*> world;
const variable ct = SymEngine::symbol("ct");
const variable x = SymEngine::symbol("x");
const variable y = SymEngine::symbol("y");
const variable z = SymEngine::symbol("z");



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
    T defaultV;
    int category;//the category assigned current categories:


    /*
     */
    explicit GlobalVariable(T val, const int cat)
    {
        id=maxID++;
        value=val;
        defaultV=val;
        category=cat;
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
    T getValue()
    {
        return value;
    }
    void resetValue()
    {
        value=defaultV;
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


inline std::mutex settingsMutexR;//used for settings that are used in the render thread
inline std::mutex settingsMutexP;//used for settings that are used in the main thread

inline GlobalVariable<float> zNear(0.1,3);
inline GlobalVariable<float> zFar(100.0,3);
inline GlobalVariable<float> fOV(90.0f,3);//degrees
inline GlobalVariable<double> sensKey(3.0,2);
inline GlobalVariable<double> sensX(0.1,2);
inline GlobalVariable<double> sensY(0.1,2);
inline GlobalVariable<float> forwardMoveExcel(0.1,2);
inline GlobalVariable<float> backwardMoveExcel(0.1,2);
inline GlobalVariable<float> sideMoveExcel(0.1,2);
inline GlobalVariable<float> yMoveExcel(0.1,2);
inline GlobalVariable<double> camSpeed(1.0,2);

//inline GlobalVariable maxFPS(3.0,2);





//TODO
static void setOptimalSettings()
{

}


//variables that the user will likely never need to edit (or are onStart stuff)
struct GlobalVariables{
    //TODO: make settings menu to change the variables that may need changing
    static constexpr int initWidth = 800;
    static constexpr int initHeight = 600;


    inline static float aspectRatio=static_cast<float>(initWidth)/static_cast<float>(initHeight);


};
