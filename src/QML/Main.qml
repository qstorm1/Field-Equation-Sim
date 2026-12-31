import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import GravitationalLensingSimulationURI


//list of fonts: https://en.wikipedia.org/wiki/List_of_typefaces_included_with_Microsoft_Windows
//A majority if not all the code here happens on the gui thread
Window {

    //this is the object loaded on the side menu. if an object is being created or edited, the variables for that object go here
    //when objectExists is false that means rendering just a list of objects from the world.
    //These are all values that are stored on the "front end" (though there technically is no front end, I'm just referring to the gui thread, the point is, these values are stored here).
    //When the save button is pressed, these values are sent to the world and saved to whatever the objectID stored is
    QtObject {
        id: currentLoadedObject
        //if false, then we want to use the list of object rectangle
        property bool objectExists: false
        property bool isNew: false //When creating a new object this will be true
        property bool isPaused: true //weather the simulation is paused

        //these are all values stored in the gui thread that represent the data that is being edited
        property vector3d position: Qt.vector3d(0,0,0)
        property vector3d velocity: Qt.vector3d(0,0,0)
        property vector3d acceleration: Qt.vector3d(0,0,0)
        property string name: "unnamed"
        property int id: 0
        property double mass: 1
        property double radius: 1

    }

    QtObject {
        id: settings

        //setup info
        property bool isSetting: false

        //rendering settings
        property double zNear: 0.1
        property double zFar: 1000
        property double fOV: 90


        //The actually important stuff


    }

    id: "window"


    //TODO: make these change like clion boxes
    //global variables, these are all ratios so I wouldn't recommend editing them unless you know what your doing
    property double sideBarWidth: 1/3
    property double upBarHeight: 1/14
    property double borderGUI: 1/40
    property double thingSize: 1/9
    property double objectInfoSize: 1/20
    property double settingsBorderOuter: 1/8
    property double settingsBorderInner: 1/12



    //window information
    color: "black"
    visible: true
    width: 720//TODO: make a public slot that gets the GlobalVariables.initWidth/initHeight
    height: 480



    //this is the openGL renderer, it also allows us to edit objects from a world
    WorldRenderer{
        id:worldRenderer
        x:0
        y:0
        width: window.width*(1-sideBarWidth)
        height: window.height

        //crosshair code
        Image{
            anchors.centerIn: parent
            width: worldRenderer.width/15
            height: worldRenderer.width/15
            source: "../../assets/gui/crosshair.png"
            fillMode:Image.Stretch
        }


        property bool mouseHidden: false

        //handles user keyboard input, anything with a variable is likely located in a timer and we use a variable to make the input work even when your holding down the key
        property bool wOn: false
        property bool aOn: false
        property bool sOn: false
        property bool dOn: false
        property bool spaceOn: false
        property bool shiftOn: false
        property bool leftOn: false
        property bool rightOn: false
        property bool upOn: false
        property bool downOn: false
        property bool arrowControlCam: true
        focus: true
        Keys.onPressed: (event)=> {
            if(event.key == Qt.Key_Escape){
                if(worldRenderer.mouseHidden==false){
                    settings.isSetting=!settings.isSetting;
                    //fixes some bugs
                    worldRenderer.mouseHidden=false;
                }
                else{
                    //trigger escape from screen
                    escapeScreen(worldRenderer.mouseHidden);
                    worldRenderer.mouseHidden=!worldRenderer.mouseHidden;
                }
            }
            if(event.key == Qt.Key_S){
                sOn=true;
            }
            if(event.key == Qt.Key_W){
                wOn=true;
            }
            if(event.key == Qt.Key_A){
                aOn=true;
            }
            if(event.key == Qt.Key_D){
                dOn=true;
            }
            if(event.key == Qt.Key_Shift){
                shiftOn=true;
            }
            if(event.key == Qt.Key_Space){
                spaceOn=true;
            }
            if(event.key == Qt.Key_Left){
                leftOn=true;
            }
            if(event.key == Qt.Key_Right){
                rightOn=true;
            }
            if(event.key == Qt.Key_Up){
                upOn=true;
            }
            if(event.key == Qt.Key_Down){
                downOn=true;
            }
            event.accepted=true;
        }

        Keys.onReleased: (event)=>{
            if(event.key == Qt.Key_S){
                sOn=false;
            }
            if(event.key == Qt.Key_W){
                wOn=false;
            }
            if(event.key == Qt.Key_A){
                aOn=false;
            }
            if(event.key == Qt.Key_D){
                dOn=false;
            }
            if(event.key == Qt.Key_Shift){
                shiftOn=false;
            }
            if(event.key == Qt.Key_Space){
                spaceOn=false;
            }
            if(event.key == Qt.Key_Left){
                leftOn=false;
            }
            if(event.key == Qt.Key_Right){
                rightOn=false;
            }
            if(event.key == Qt.Key_Up){
                upOn=false;
            }
            if(event.key == Qt.Key_Down){
                downOn=false;
            }
            event.accepted=true;
        }

        Timer {
            //update every 20ms (50 times a second)
            interval: 20
            running:true
            repeat:true
            onTriggered: {
                if(worldRenderer.wOn||worldRenderer.upOn && !worldRenderer.arrowControlCam){
                    mForward()
                }
                if(worldRenderer.sOn||worldRenderer.downOn && !worldRenderer.arrowControlCam){
                    mBackward()
                }
                if(worldRenderer.aOn||worldRenderer.leftOn && !worldRenderer.arrowControlCam){
                    mLeft()
                }
                if(worldRenderer.dOn||worldRenderer.rightOn && !worldRenderer.arrowControlCam){
                    mRight()
                }
                if(worldRenderer.shiftOn){
                    mDown()
                }
                if(worldRenderer.spaceOn){
                    mUp()
                }
                if(worldRenderer.arrowControlCam && worldRenderer.leftOn){
                    tLeft()
                }
                if(worldRenderer.arrowControlCam && worldRenderer.rightOn){
                    tRight()
                }
                if(worldRenderer.arrowControlCam && worldRenderer.upOn){
                    tUp()
                }
                if(worldRenderer.arrowControlCam && worldRenderer.downOn){
                    tDown()
                }
                if(worldRenderer.mouseHidden) {
                    worldRenderer.updateMouse(worldRenderer.mapToGlobal(0, 0).x + worldRenderer.width / 2, worldRenderer.mapToGlobal(0, 0).y + worldRenderer.width / 2);
                }
            }
        }



        MouseArea {
            //hides mouse if screen hidden
            anchors.fill: parent
            cursorShape: worldRenderer.mouseHidden ? Qt.BlankCursor : Qt.CrossCursor
            hoverEnabled: true



            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onClicked: (mouse)=>{
                if((mouse.button == Qt.LeftButton ||mouse.button ==  Qt.RightButton) && worldRenderer.mouseHidden==false){
                    escapeScreen(worldRenderer.mouseHidden)
                    worldRenderer.mouseHidden=true;
                }
            }
        }
    }

    //tbh idk why I did these in functions but too late to stop now :D
    //they each connect to code in the worldRenderer.h file
    function escapeScreen(mouseStat){
        //worldRenderer.setScreenFocused(mouseStat);
    }

    function mForward(){
        worldRenderer.moveForward()
    }
    function mBackward(){
        worldRenderer.moveBackward()
    }
    function mLeft(){
        worldRenderer.moveLeft()
    }
    function mRight(){
        worldRenderer.moveRight()
    }
    function mUp(){
        worldRenderer.moveUp()
    }
    function mDown(){
        worldRenderer.moveDown()
    }
    function tUp(){
        worldRenderer.turnUp()
    }
    function tDown(){
        worldRenderer.turnDown()
    }
    function tLeft(){
        worldRenderer.turnLeft()
    }
    function tRight(){
        worldRenderer.turnRight()
    }

    //TODO: add a setting that removes this precision
    //function roundTo(value, precision){
    //    return Math.round(value*Math.pow(10,precision))/Math.pow(10,precision);
    //}


    //this is the side menu it is located on the right side of the screen and is 1/3rd the width of the screen as of writing (determined by sideBarWidth)
    Rectangle{
        id: sideMenu
        x:window.width*(1-window.sideBarWidth)
        y:0
        width: window.width*window.sideBarWidth
        height: window.height
        color: "white"

        //the box area at the top of the side menu
        Rectangle{
            id:topBox
            x:0
            y:0
            width:parent.width
            height:parent.height*upBarHeight
            color:"gray"
            border.color:"black"
            Button {
                id:createNewItem
                background: Rectangle {
                    color: parent.down ? "#5f5f5f" : (parent.hovered ? "#8e8b8b" : "#afafaf")
                    Image{
                        anchors.fill: parent
                        source: "../../assets/gui/create-new-object-icon.png"
                        fillMode:Image.Stretch
                    }

                }
                //TODO: make these dynamically resize
                x:2
                y:2
                width:topBox.height-4
                height:topBox.height-4
                onClicked:{
                    //we don't want to update the world in the main thread so we just update the stuff in the gui thread
                    currentLoadedObject.isNew=true
                    currentLoadedObject.objectExists=true
                    currentLoadedObject.name="unnamed"
                    currentLoadedObject.position=Qt.vector3d(0,0,0);
                    currentLoadedObject.velocity=Qt.vector3d(0,0,0);
                    currentLoadedObject.mass=1
                    currentLoadedObject.radius=1
                    currentLoadedObject.id=-1
                    worldRenderer.focus = true;
                }
            }

            //button that calls the simulation to run
            Button {
                id:runSim
                background: Rectangle {
                    color: parent.down ? "#5f5f5f" : (parent.hovered ? "#8e8b8b" : "#afafaf")
                    Loader {
                        anchors.fill: parent
                        sourceComponent: currentLoadedObject.isPaused ? playButtonImage : pauseButtonimage
                    }
                    Component {
                        id:playButtonImage
                        Image {
                            anchors.fill: parent
                            source: "../../assets/gui/play-button-icon.png"
                            fillMode: Image.Stretch
                        }

                    }

                    Component {
                        id:pauseButtonimage
                        Image {
                            anchors.fill: parent
                            source: "../../assets/gui/pause-button-icon.png"
                            fillMode: Image.Stretch
                        }

                    }
                }



                x:topBox.width-topBox.height-2
                y:2
                width:topBox.height-4
                height:topBox.height-4

                onClicked:{
                    currentLoadedObject.isPaused = !currentLoadedObject.isPaused
                    worldRenderer.updatePauseStatus(currentLoadedObject.isPaused)
                    worldRenderer.focus = true;

                }

            }


            //when clicked activate an instance of the settings menu
            /*
            * ToDo: SETTINGS SHOULD OPEN UP A GUI MENU OF THE RUN SETTINGS
            * Stuff to include: Precision level, PN/PM levels, what metric to use, precision of object input data, units of time and distance
            * AND AN AUTO VERSION THAT AUTODETECTS THE BEST SETTINGS (coded later)
            * */
            Button {
                id:settingsActivate
                background: Rectangle {
                    color: parent.down ? "#5f5f5f" : (parent.hovered ? "#8e8b8b" : "#afafaf")
                    Image {
                        anchors.fill: parent
                        source: "../../assets/gui/settings-icon.png"
                        fillMode:Image.Stretch
                    }
                }
                x:topBox.width-topBox.height - 2 - topBox.height - 4
                y:2
                width:topBox.height-4
                height:topBox.height-4

                onClicked: {
                    settings.isSetting=!settings.isSetting
                    worldRenderer.focus = true;

                }




            }

        }


        //this is where the rest of the stuff goes
        Rectangle{
            id: contentBox
            x:0
            y:parent.height*upBarHeight
            width:parent.width
            height:parent.height-(parent.height*upBarHeight)
            color:"white"
            border.color:"black"
            //this is the rectangle inside the border
            Rectangle {
                id:contentArea
                //it is calculated based on window size rather then
                x: borderGUI * window.width
                y: borderGUI * window.height
                width: parent.width-(borderGUI*window.width*2)
                height: parent.height-(borderGUI*window.height)
                //if there currently is an object loaded, then render the edit Item
                Loader {
                    anchors.fill: parent
                    sourceComponent: currentLoadedObject.objectExists ? editObj : defaultContentBox

                    //make sure that buttons that are specific for the world renderer are used after button interaction
                    onLoaded: {
                        if(sourceComponent==defaultContentBox){
                            worldRenderer.focus=true;
                        }
                    }
                }
            }
            Component {
                id: editObj
                ScrollView {
                    width:contentArea.width
                    height:contentArea.height
                    Column {
                        //this is what the content box contains when no objects are being created/edited
                        width: contentArea.width
                        spacing: 10
                        Rectangle {
                            id:nameSection
                            width:parent.width
                            height:objectInfoSize*window.height
                            Rectangle {
                                width:parent.width/3
                                height:parent.height
                                color: "transparent"
                                Text {
                                    text: "Name:"
                                    anchors.fill:parent
                                    color:"black"

                                    //auto resize the font
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    font.pixelSize: 72

                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true

                                }
                            }
                            Rectangle {
                                x:parent.width/3
                                width:parent.width*2/3
                                height:parent.height
                                color: "transparent"
                                border.color:"black"
                                TextInput{
                                    anchors.centerIn:parent
                                    width: parent.width*0.9
                                    height: parent.height*0.9
                                    text: currentLoadedObject.name
                                    font.pixelSize: window.height/30.0


                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true

                                    clip:true

                                    onAccepted: {
                                        currentLoadedObject.name=text
                                    }
                                    onEditingFinished: {
                                        currentLoadedObject.name=text
                                    }
                                }
                            }
                        }
                        Rectangle {
                            id:idSection
                            width:parent.width
                            height:objectInfoSize*window.height
                            Text {
                                text: "Object ID: " + currentLoadedObject.id
                                anchors.fill:parent
                                color:"black"

                                //auto resize the font
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 8
                                font.pixelSize: 72

                                //set the font
                                font.family: "Serif"
                                font.bold: true
                            }
                        }
                        Rectangle {
                            id:position
                            width:parent.width
                            height:objectInfoSize*window.height
                            border.color:"black"
                            //TODO: you can scroll when the textbox is focuses and the values will go up/down
                            Rectangle{
                                width:parent.width/3
                                height:parent.height
                                //|   |         |
                                //  ^
                                Text {
                                    text: "Pos:"
                                    anchors.fill:parent
                                    color:"black"

                                    //auto resize the font
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    font.pixelSize: 72

                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true
                                }
                            }
                            Rectangle{
                                id:posHolder
                                x:parent.width/3
                                width:parent.width*2/3
                                height:parent.height
                                border.color:"black"
                                Rectangle {
                                    id:xHolder
                                    x: 1
                                    y: 1
                                    width: parent.width / 3 - 2
                                    height: parent.height - 2
                                    border.color: "black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        text: currentLoadedObject.position.x.toExponential(2)
                                        clip:true
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true


                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.x=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.x=text
                                            worldRenderer.focus = true;
                                        }

                                    }
                                }

                                Rectangle {
                                    x: 1 + parent.width / 3
                                    y: 1
                                    width: parent.width / 3 - 2
                                    height: parent.height - 2
                                    border.color: "black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        text: currentLoadedObject.position.y.toExponential(2)
                                        clip:true
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true

                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.y=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.y=text
                                            worldRenderer.focus = true;

                                        }

                                    }
                                }

                                Rectangle{
                                    x:1+parent.width*2/3
                                    y:1
                                    width:parent.width/3-2
                                    height:parent.height-2
                                    border.color:"black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        text: currentLoadedObject.position.z.toExponential(2)
                                        clip:true
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true



                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.z=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.position.z=text
                                            worldRenderer.focus = true;

                                        }
                                    }
                                }
                            }

                        }

                        Rectangle {
                            id:velocity
                            width:parent.width
                            height:objectInfoSize*window.height
                            border.color:"black"
                            //TODO: you can scroll when the textbox is focuses and the values will go up/down
                            Rectangle{
                                width:parent.width/3
                                height:parent.height
                                //|   |         |
                                //  ^
                                Text {
                                    text: "Vel:"
                                    anchors.fill:parent
                                    color:"black"

                                    //auto resize the font
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    font.pixelSize: 72

                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true
                                }
                            }
                            Rectangle{
                                id:velHolder
                                x:parent.width/3
                                width:parent.width*2/3
                                height:parent.height
                                border.color:"black"
                                Rectangle {
                                    id:vxHolder
                                    x: 1
                                    y: 1
                                    width: parent.width / 3 - 2
                                    height: parent.height - 2
                                    border.color: "black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        text: currentLoadedObject.velocity.x.toExponential(2)
                                        clip:true
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true


                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.x=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.x=text
                                            worldRenderer.focus = true;

                                        }

                                    }
                                }

                                Rectangle {
                                    x: 1 + parent.width / 3
                                    y: 1
                                    width: parent.width / 3 - 2
                                    height: parent.height - 2
                                    border.color: "black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        text: currentLoadedObject.velocity.y.toExponential(2)
                                        clip:true
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true

                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.y=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.y=text
                                            worldRenderer.focus = true;

                                        }

                                    }
                                }

                                Rectangle{
                                    x:1+parent.width*2/3
                                    y:1
                                    width:parent.width/3-2
                                    height:parent.height-2
                                    border.color:"black"
                                    TextInput {
                                        anchors.centerIn: parent
                                        width: parent.width*0.9
                                        height: parent.height*0.9
                                        text: currentLoadedObject.velocity.z.toExponential(2)
                                        clip:true
                                        font.pixelSize: window.height/30.0


                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true



                                        validator: DoubleValidator{
                                            decimals: 10
                                            locale: "C"
                                        }
                                        onEditingFinished: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.z=text
                                            worldRenderer.focus = true;

                                        }
                                        onAccepted: {
                                            if(acceptableInput)
                                                currentLoadedObject.velocity.z=text
                                            worldRenderer.focus = true;

                                        }
                                    }
                                }
                            }

                        }

                        Rectangle {
                            id:massSection
                            width:parent.width
                            height:objectInfoSize*window.height
                            Rectangle {
                                width:parent.width/3
                                height:parent.height
                                color: "transparent"
                                Text {
                                    text: "Mass:"
                                    anchors.fill:parent
                                    color:"black"

                                    //auto resize the font
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    font.pixelSize: 72

                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true

                                }
                            }
                            Rectangle {
                                x:parent.width/3
                                width:parent.width*2/3
                                height:parent.height
                                color: "transparent"
                                border.color:"black"
                                TextInput{
                                    anchors.centerIn:parent
                                    width: parent.width*0.9
                                    height: parent.height*0.9
                                    text: currentLoadedObject.mass.toExponential(2)
                                    clip:true
                                    font.pixelSize: window.height/30.0


                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true
                                    validator: DoubleValidator{
                                        decimals: 10
                                        locale: "C"
                                    }
                                    onAccepted: {
                                        if(acceptableInput)
                                            currentLoadedObject.mass=text
                                        worldRenderer.focus = true;

                                    }
                                    onEditingFinished: {
                                        if(acceptableInput)
                                            currentLoadedObject.mass=text
                                        worldRenderer.focus = true;

                                    }
                                }
                            }
                        }
                        Rectangle {
                            id:radiusSection
                            width:parent.width
                            height:objectInfoSize*window.height
                            Rectangle {
                                width:parent.width/3
                                height:parent.height
                                color: "transparent"
                                Text {
                                    text: "Radius:"
                                    anchors.fill:parent
                                    color:"black"

                                    //auto resize the font
                                    fontSizeMode: Text.Fit
                                    minimumPixelSize: 8
                                    font.pixelSize: 72

                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true

                                }
                            }
                            Rectangle {
                                x:parent.width/3
                                width:parent.width*2/3
                                height:parent.height
                                color: "transparent"
                                border.color:"black"
                                TextInput{
                                    anchors.centerIn:parent
                                    width: parent.width*0.9
                                    height: parent.height*0.9
                                    text: currentLoadedObject.radius.toExponential(2)
                                    clip:true
                                    font.pixelSize: window.height/30.0


                                    //set the font
                                    font.family: "Serif"
                                    font.bold: true

                                    validator: DoubleValidator{
                                        decimals: 10
                                        locale: "C"
                                    }
                                    onAccepted: {
                                        if(acceptableInput)
                                            currentLoadedObject.radius=text
                                        worldRenderer.focus = true;

                                    }
                                    onEditingFinished: {
                                        if(acceptableInput)
                                            currentLoadedObject.radius=text
                                        worldRenderer.focus = true;

                                    }
                                }
                            }
                        }
                        //the save/cancel/delete buttons that are at the bottom
                        Rectangle {
                            id: bottomButtons
                            border.color: "black"
                            width:parent.width;
                            height:thingSize*window.height
                            //move all the data stored in the local gui thread into the world thread
                            Button {
                                id:saveButton
                                x:3
                                y:3
                                width:parent.width/3-6
                                height:parent.height-6
                                background: Rectangle {
                                    color: parent.down ? "#47bd4c" : (parent.hovered ? "#aaff00" : "#74ec12")
                                    border.color:"black"
                                    Text{
                                        anchors.fill:parent
                                        anchors.margins: 10
                                        color:"black"
                                        text:"Save"

                                        //auto resize the font
                                        fontSizeMode: Text.Fit
                                        minimumPixelSize: 8
                                        font.pixelSize: 72

                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true
                                    }
                                }
                                onClicked:{
                                    //the world renderer connects the gui thread to the rest of the world, what this code does is it
                                    currentLoadedObject.objectExists=false;
                                    //if we are creating a new object, we tell the world renderer to add a new object to the world
                                    if(currentLoadedObject.isNew){
                                        worldRenderer.addNewObject(currentLoadedObject.name,
                                            currentLoadedObject.position.x,currentLoadedObject.position.y,currentLoadedObject.position.z,
                                            currentLoadedObject.mass,currentLoadedObject.radius,
                                            currentLoadedObject.velocity.x, currentLoadedObject.velocity.y, currentLoadedObject.velocity.z)
                                        currentLoadedObject.isNew=false
                                    }
                                    else {
                                        //if we are not creating a new object, the world renderer searches for the object with the id stored in the settings and saves it's values accordingly
                                        worldRenderer.saveObjectSettings(currentLoadedObject.id, currentLoadedObject.name,
                                            currentLoadedObject.position.x, currentLoadedObject.position.y, currentLoadedObject.position.z,
                                            currentLoadedObject.mass, currentLoadedObject.radius,
                                            currentLoadedObject.velocity.x, currentLoadedObject.velocity.y, currentLoadedObject.velocity.z)
                                    }
                                    worldRenderer.focus = true;
                                }
                            }
                            //since all of the data is stored locally, we don't have to remove the information stored in the object
                            Button {
                                id:cancelButton
                                x:parent.width/3+3
                                y:3
                                width:parent.width/3-6
                                height:parent.height-6
                                background: Rectangle {
                                    color: parent.down ? "#323232" : (parent.hovered ? "#acacac" : "#636363")
                                    border.color:"black"
                                    Text{
                                        anchors.fill:parent
                                        anchors.margins: 10
                                        color:"black"
                                        text:"Cancel"

                                        //auto resize the font
                                        fontSizeMode: Text.Fit
                                        minimumPixelSize: 8
                                        font.pixelSize: 72

                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true

                                    }
                                }
                                onClicked: {
                                    currentLoadedObject.objectExists=false
                                    currentLoadedObject.isNew=false
                                    worldRenderer.focus = true;

                                }
                            }
                            Button {
                                id:deleteButton
                                x:parent.width*2/3+3
                                y:3
                                width:parent.width/3-6
                                height:parent.height-6
                                background: Rectangle {
                                    color: parent.down ? "#7c0606" : (parent.hovered ? "#ff0000" : "#ec1212")
                                    border.color:"black"
                                    Text{
                                        anchors.fill:parent
                                        anchors.margins: 10
                                        color:"black"
                                        text:"Delete"

                                        //auto resize the font
                                        fontSizeMode: Text.Fit
                                        minimumPixelSize: 8
                                        font.pixelSize: 72

                                        //set the font
                                        font.family: "Serif"
                                        font.bold: true
                                    }
                                }
                                onClicked: {
                                    //If it's a new object, do the same thing as canceling
                                    currentLoadedObject.objectExists=false;
                                    if(currentLoadedObject.isNew){
                                        currentLoadedObject.objectExists=false
                                        currentLoadedObject.isNew=false
                                    }//if it's not a new object, we remove the object with the local id from the world
                                    else {
                                        worldRenderer.removeObject(currentLoadedObject.id)
                                    }
                                    worldRenderer.focus = true;
                                }
                            }
                        }


                    }
                    ScrollBar.vertical: ScrollBar{
                        active:true
                    }
                }
            }

            //this is the box that shows when the list of objects in a world
            //if a button is clicked, then it will input a string
            Component {
                id: defaultContentBox
                ListView {
                    width: contentArea.width
                    height: contentArea.height
                    spacing: 10
                    clip:true
                    model: worldRenderer.world    //calls the getWorld() function in WorldRenderer.cpp
                    delegate: Button {
                        required property string modelData
                        property var parts: modelData.split('|')
                        property var pos: parts[2].split(',')
                        property var vel: parts[5].split(',')
                        width: contentArea.width
                        height: thingSize*window.height
                        background: Rectangle {
                            color: parent.down ? "#c3a4a4" : (parent.hovered ? "#f1e7e7" : "#ec1212")
                            border.color: "black"
                            Text {
                                anchors.fill:parent
                                anchors.margins: 20
                                color:"black"
                                text: parts[1]

                                //auto resize the font
                                fontSizeMode: Text.Fit
                                minimumPixelSize: 8
                                font.pixelSize: 72

                                //set the font
                                font.family: "Comic Sans"
                                font.bold: true

                            }
                        }
                        onClicked: {
                            currentLoadedObject.objectExists = true
                            currentLoadedObject.id = parts[0]
                            currentLoadedObject.name = parts[1]
                            currentLoadedObject.position = Qt.vector3d(+pos[0], +pos[1], +pos[2])
                            currentLoadedObject.mass=parts[3]
                            currentLoadedObject.radius=parts[4]
                            currentLoadedObject.velocity=Qt.vector3d(+vel[0],+vel[1],+vel[2])
                            worldRenderer.focus = true;

                        }

                    }

                    ScrollBar.vertical: ScrollBar {
                        active:true
                    }

                }
            }
//            ColumnLayout {
//                id: objectEditting
//            }
        }

    }

    Loader{
        visible: settings.isSetting
        sourceComponent: settingsMenuComp

    }
    Component {
        id: settingsMenuComp
        Rectangle {
            id: iDONTWANTONAMETHINGSANYMORE
            property bool dropdown1On: false
            property bool dropdown2On: false
            property bool dropdown3On: false
            property bool dropdown4On: false
            property bool dropdown5On: false
            x: window.width * settingsBorderOuter
            y: window.height * settingsBorderOuter
            width: window.width * (1 - 2 * settingsBorderOuter)
            height: window.height * (1 - 2 * settingsBorderOuter)
            color: "gray"
            Rectangle {
                id: topSettingsMenu
                x: 0
                y: 0
                width: parent.width
                height: window.height/20
                color: "#c6c1c1"
                Button {
                    id:apply
                    x: parent.width-parent.height/10-parent.width/10
                    y: parent.height/10
                    width:parent.width/10
                    height:parent.height-parent.height/5
                    background: Rectangle {
                        color: parent.down ? "#ffffff" : (parent.hovered ? "#faeaea" : "#c1bfbf")
                        Text {
                            anchors.fill: parent
                            anchors.centerIn: parent
                            text:"Apply"
                            color:"black"
                        }
                    }
                }
                Button {
                    id:cancel
                    x: parent.width-parent.height/10-parent.width/5
                    y: parent.height/10
                    width:parent.width/10
                    height:parent.height-parent.height/5
                    background: Rectangle {
                        color: parent.down ? "#ffffff" : (parent.hovered ? "#faeaea" : "#c1bfbf")
                        Text {
                            anchors.fill: parent
                            anchors.centerIn: parent
                            text:"Cancel"
                            color:"black"
                        }
                    }
                }
            }
            Rectangle {
                id:mainSettingsMenu
                x:window.width*settingsBorderInner
                y:topSettingsMenu.height+window.height*settingsBorderInner
                width: parent.width-2*window.width*settingsBorderInner
                height:parent.height-topSettingsMenu.height-window.height*settingsBorderInner
                color: "gray"
                ScrollView {
                    anchors.fill:parent
                    Column {
                        width: mainSettingsMenu.width
                        spacing: 20
                        Button {
                            id: dropdown1
                            width:mainSettingsMenu.width
                            height:30
                            Text{
                                id: runSettingsText
                                anchors.fill:parent
                                text: " → Run Settings"
                            }
                            onClicked: {
                                iDONTWANTONAMETHINGSANYMORE.dropdown1On=!iDONTWANTONAMETHINGSANYMORE.dropdown1On
                                if(iDONTWANTONAMETHINGSANYMORE.dropdown1On){
                                    runSettingsText.text = " ↓ Run Settings"
                                }else{
                                    runSettingsText.text = " → Run Settings"
                                }
                            }
                        }
                        Loader {
                            sourceComponent: iDONTWANTONAMETHINGSANYMORE.dropdown1On ? dropdownContent1 : nullSetting
                        }

                        Button {
                            id: dropdown2
                            width:mainSettingsMenu.width
                            height:30
                            Text{
                                id: cameraSettingsText
                                anchors.fill:parent
                                text: " → Camera Settings"
                            }
                            onClicked: {
                                iDONTWANTONAMETHINGSANYMORE.dropdown2On=!iDONTWANTONAMETHINGSANYMORE.dropdown2On
                                if(iDONTWANTONAMETHINGSANYMORE.dropdown2On){
                                    cameraSettingsText.text = " ↓ Camera Settings"
                                }else{
                                    cameraSettingsText.text = " → Camera Settings"
                                }
                            }
                        }
                        Loader {
                            sourceComponent: iDONTWANTONAMETHINGSANYMORE.dropdown2On ? dropdownContent2 : nullSetting
                        }

                        Button {
                            id: dropdown3
                            width:mainSettingsMenu.width
                            height:30
                            Text{
                                id: renderSettingsText
                                anchors.fill:parent
                                text: " → Render Settings"
                            }
                            onClicked: {
                                iDONTWANTONAMETHINGSANYMORE.dropdown3On=!iDONTWANTONAMETHINGSANYMORE.dropdown3On
                                if(iDONTWANTONAMETHINGSANYMORE.dropdown3On){
                                    renderSettingsText.text = " ↓ Render Settings"
                                }else{
                                    renderSettingsText.text = " → Render Settings"
                                }
                            }
                        }
                        Loader {
                            sourceComponent: iDONTWANTONAMETHINGSANYMORE.dropdown3On ? dropdownContent3 : nullSetting
                        }

                        Button {
                            id: dropdown4
                            width:mainSettingsMenu.width
                            height:30

                            Text{
                                id: windowSettingsText
                                anchors.fill:parent
                                text: " → Window Settings"
                            }
                            onClicked: {
                                iDONTWANTONAMETHINGSANYMORE.dropdown4On=!iDONTWANTONAMETHINGSANYMORE.dropdown4On
                                if(iDONTWANTONAMETHINGSANYMORE.dropdown4On){
                                    windowSettingsText.text = " ↓ Window Settings"
                                }else{
                                    windowSettingsText.text = " → Window Settings"
                                }
                            }
                        }
                        Loader {
                            sourceComponent: iDONTWANTONAMETHINGSANYMORE.dropdown4On ? dropdownContent4 : nullSetting
                        }


                        Button {
                            id: dropdown5
                            width:mainSettingsMenu.width
                            height:30

                            Text{
                                id: controlsSettingText
                                anchors.fill:parent
                                text: " → Controls"
                            }
                            onClicked: {
                                iDONTWANTONAMETHINGSANYMORE.dropdown5On=!iDONTWANTONAMETHINGSANYMORE.dropdown5On
                                if(iDONTWANTONAMETHINGSANYMORE.dropdown5On){
                                    controlsSettingText.text = " ↓ Controls"
                                }else{
                                    controlsSettingText.text = " → Controls"
                                }
                            }
                        }
                        Loader {
                            sourceComponent: iDONTWANTONAMETHINGSANYMORE.dropdown5On ? dropdownContent5 : nullSetting
                        }





                        //the interior settings
                        Component{
                            id: dropdownContent1
                            Column{
                                spacing:10
                                Rectangle{
                                    x:mainSettingsMenu.width*1/20
                                    y:0
                                    width:mainSettingsMenu.width*19/20
                                    height:30
                                    color:"black"
                                    Text{
                                        width:parent.width*3/10
                                        text: "setting 1:"
                                        color:"red"
                                    }
                                    Button {
                                        x:parent.width*7/10
                                        y:1
                                        width:parent.width*2/10
                                        height:28

                                    }
                                }
                            }

                        }
                        Component{
                            id: dropdownContent2
                            Rectangle{
                                x:0
                                y:0
                                width:mainSettingsMenu.width
                                height:100
                                color:"black"
                            }
                        }
                        Component{
                            id: dropdownContent3
                            Rectangle{
                                x:0
                                y:0
                                width:mainSettingsMenu.width
                                height:100
                                color:"black"
                            }
                        }
                        Component{
                            id: dropdownContent4
                            Rectangle{
                                x:0
                                y:0
                                width:mainSettingsMenu.width
                                height:100
                                color:"black"
                            }
                        }
                        Component{
                            id: dropdownContent5
                            Rectangle{
                                x:0
                                y:0
                                width:mainSettingsMenu.width
                                height:100
                                color:"black"
                            }
                        }
                        Component {
                            id:nullSetting
                            Rectangle{
                                x:0
                                y:0
                                width:mainSettingsMenu.width
                                height:0
                                color:"black"
                            }
                        }
                    }
                }
            }



        }
    }
}