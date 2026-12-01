import QtQuick
import QtQuick.Layouts
import GravitationalLensingSimulationURI

Window {
    visible: true
    width: 720
    height: 480
    RowLayout {
        rendererGLS{
            id:sim
            Layout.fillWidth: true
            Layout.fillHeight: true
            mass: slider.value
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