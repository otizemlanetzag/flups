//% weight=100 color=#0fbc11 icon="\uf001" block="sound dino"
namespace pitchDetector {

    //% block="hz of sound"
    //% weight=90
    export function getFrequency(): number {
        return getFrequencyCpp();
    }

    //% shim=pitchDetector::getFrequencyCpp
    function getFrequencyCpp(): number {
        return 440;
    }
}
