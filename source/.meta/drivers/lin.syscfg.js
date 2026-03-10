
let common = system.getScript("/common");
let soc = system.getScript(`/soc/${common.getSocName()}/drivers`);

function getModule() {

    let driverVer = soc.getDriverVer("lin");

    return system.getScript(`/drivers/lin/${driverVer}/lin`);
}

exports = getModule();
