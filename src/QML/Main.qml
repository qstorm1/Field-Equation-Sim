import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import GravitationalLensingSimulationURI


Window {
    visible: true
    width: 720
    height: 480
    RowLayout {
        anchors.fill: parent
        SphereRenderer{
            id:sim
            Layout.fillWidth: true
            Layout.fillHeight: true
            testRadius: slider.value
        }
        Slider {
            id: slider
            orientation: Qt.Vertical
            to: 10;
            value: 1
            Layout.fillHeight: true
        }
    }

}