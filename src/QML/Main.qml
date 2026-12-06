import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import GravitationalLensingSimulationURI

//A majority if not all the code here happens on the gui thread
Window {
    QtObject {
        id: currentLoadedObject
        property bool objectExists: false
        property vector3d position: Qt.vector3d(0,0,0)
        property vector3d velocity: Qt.vector3d(0,0,0)
        property vector3d acceleration: Qt.vector3d(0,0,0)
        property string name: "unnamed"

    }

    id: "window"


    //TODO: make these change like clion boxes
    //global variables, these are all ratios so I wouldn't recommend editting them unless you know what your doing
    property double sideBarWidth: 1/3
    property double upBarHeight: 1/14
    property double borderGUI: 1/40
    property int thingSize: 50



    color: "black"
    visible: true
    width: 720
    height: 480






    WorldRenderer{
        id:worldRenderer
        x:0
        y:0
        width: window.width*(1-sideBarWidth)
        height: window.height
    }






    Rectangle{
        id: sideMenu
        x:window.width*(1-window.sideBarWidth)
        y:0
        width: window.width*window.sideBarWidth
        height: window.height
        color: "white"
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
                x:2
                y:2
                width:topBox.height-4
                height:topBox.height-4
            }
            Button {
                id:settings
                background: Rectangle {
                    color: parent.down ? "#5f5f5f" : (parent.hovered ? "#8e8b8b" : "#afafaf")
                    Image {
                        anchors.fill: parent
                        source: "../../assets/gui/settings-icon.png"
                        fillMode:Image.Stretch
                    }
                }
                x:topBox.width-topBox.height-2
                y:2
                width:topBox.height-4
                height:topBox.height-4

            }

        }
        Rectangle{
            id: contentBox
            x:0
            y:parent.height*upBarHeight
            width:parent.width
            height:parent.height
            color:"white"
            border.color:"black"
            Loader{
                anchors.fill: parent
                sourceComponent: currentLoadedObject.objectExists ? setBoxToObj : defaultContentBox
            }
            Component {
                id: setBoxToObj
                ColumnLayout {
                    //this is what the content box contains when no objects are being created/edited
                    x: borderGUI * window.width
                    y: borderGUI * window.height
                    spacing:10
                    Text{
                        text: "currently not loading"
                    }
                    TextBox{
                        Text:
                    }
                    Button {
                        id:saveButton
                    }
                    Button {
                        id: deleteObject
                    }

                }
            }
            Component {
                id: defaultContentBox
                ColumnLayout {
                    //this is what the content box contains when no objects are being created/edited
                    x: borderGUI * window.width
                    y: borderGUI * window.height
                    ListView {
                        width: window.width * (sideBarWidth - 2 * borderGUI)
                        height: window.height - 100
                        spacing: 10
                        model: worldRenderer.world
                        delegate: Button {
                            required property string modelData
                            property var parts: modelData.split('|')
                            property var pos: parts[2].split(',')
                            width: parent.width
                            height: thingSize
                            background: Rectangle {
                                color: parent.down ? "#c3a4a4" : (parent.hovered ? "#f1e7e7" : "#ec1212")
                                border.color: "black"
                                Text {
                                    text: parts[1]
                                }
                            }
                            onClicked: {
                                currentLoadedObject.objectExists = true
                                currentLoadedObject.id = parts[0]
                                currentLoadedObject.name = parts[1]
                                currentLoadedObject.position = vector3d(+pos[0], +pos[1], +pos[2])
                            }
                        }
                    }

                }
            }
//            ColumnLayout {
//                id: objectEditting
//            }
        }

    }

}