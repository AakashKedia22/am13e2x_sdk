var SingleCore  = system.getTemplate('singleCore/singleCore.xdt');

const PLL_type3  = ["AM13E230x"] // QDIV, PDIV, RDIVCLK0/1/2

const device   = system.deviceData.device
var USEEXTHFCLK = system.clockTree.USEEXTHFCLK

exports = {
    SingleCore : SingleCore,
    PLL_type3 : PLL_type3,
    device : device,
    USEEXTHFCLK : USEEXTHFCLK
}