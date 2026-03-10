/*
 * Copyright (c) 2018-2019, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/*
 *  ======== outputxbar.syscfg.js ========
 */
"use strict";

let Common = system.getScript("/common");
let soc = system.getScript(`/soc/${Common.getSocName()}/drivers`);
let xbar_options = system.getScript(`/driverlib/device_driverlib_peripherals/${Common.getSocName()}/dl_xbar.js`);

/* Intro splash on GUI */
let longDescription = "The GPIO Output X-BAR takes signals from inside the device and brings them out to a GPIO"

let noPrefixOptions = xbar_options.DL_XBAR_OutputXBARSource.map(x=> ({name: x.name, displayName: x.name.replace("DL_XBAR_OUT_", "")}));

let config = [
    {
        name        : "outputNum",
        displayName : "XBAR Output",
        description : 'The output number for Output X-Bar',
        longDescription : "Configure this in the Pinmux section.",
        hidden      : false,
        default     : "N/A",
        getValue: (inst) => {
            try{
                let value = inst.peripheral.$solution.peripheralName
                // peripheral name is of format OUTPUTXBAR1. Convert that to XBAR_OUTPUT1
                if(value !== null){ return value.replace("OUTPUTXBAR", "XBAR_OUTPUT")};
            } catch(e){
                return "N/A"
            }
            return "N/A"
        }
    },
    {
        name         : "sourceSignals",
        displayName  : "Input Source Signals",
        default      : [],
        minSelections: 0,
        options      : noPrefixOptions,
        description  : "This determines the output of the xbar. If multiple sources are selected, they are OR'ed together",
    },
    {
        name        : "invertOutputBeforeLatch",
        displayName : "Invert Output Before Latch",
        description : "Inverts the Xbar output before it is latched.",
        default     : false,
    },
    {
        name        : "latchMode",
        displayName : "Select Latched Signal As Output",
        description : "Selects the latched signal as output.",
        default     : false,
    },
    {
        name        : "invertMode",
        displayName : "Invert XBAR Output",
        description : "Inverts the Xbar output",
        default     : false,
    }
]

let globalConfig = [
    {
        name        : "lockConfiguration",
        displayName : "Lock XBAR Configuration",
        description : "Locks the configuration of the XBAR",
        default     : false,
    }
]

function onValidate(inst, validation)
{
}


function pinmuxRequirements(inst)
{
    let out = {
        name              : "outputXbarPin",  /* config script name */
        displayName       : "OUTPUT XBAR Pin", /* GUI name */
        interfaceNames    : ["OUTPUTXBAR"]   /* pinmux tool name */
    };

    let resources = [];

    resources.push(out);

    let outputXbar = {
        name          : "peripheral",
        displayName   : "OUTPUT XBAR Peripheral",
        interfaceName : "OUTPUTXBAR",
        resources     : resources,
        signalTypes   : {
            out     : ['OUTPUTXBAR'],
        }
    };
    return [outputXbar];
}

function updateDotDataBase(mod, dataBase) {
    for(let inst of mod.$instances) {
        let xbarName      = inst.peripheral.$solution.peripheralName
        let gpioName      = inst.peripheral.outputXbarPin.$solution.devicePinName
        let syscfgName    = inst.$name
        let sourceSignals = inst.sourceSignals.map(x=> x.replace("DL_XBAR_OUT_","").replace("EXTADCSOC","ADCSOC"))
        let invert        = inst.invertMode ^ (inst.latchMode && inst.invertOutputBeforeLatch)

        dataBase.addXBAR(xbarName, syscfgName)
        dataBase.addGPIO(gpioName)
        for(let signal of sourceSignals){
            dataBase.addSignal(signal)
        }
        dataBase.addConnection("{" + sourceSignals.join(" ") + "}", xbarName)
        dataBase.addConnection(xbarName, gpioName, invert ? "Invert" : "")
    }
}

var outputxbarModule = {
    displayName: "OUTPUTXBAR",
    description: "OUTPUT XBAR",
    defaultInstanceName: "APP_OUTPUTXBAR_",
    longDescription: longDescription,

    maxInstances: xbar_options.DL_XBAR_OutputNum.length,
    config: config,
    validate:  onValidate,
    templates: {
        configc : "/drivers/outputxbar/"+ soc.getDriverVer("outputxbar") + "/dl_outputxbar_config.c.xdt",
        configh : "/drivers/outputxbar/"+ soc.getDriverVer("outputxbar") + "/dl_outputxbar_config.h.xdt",
        Call: true,
        Reset: true,
        Power: true,
        Pinmux: true,
        Function: true
    },

    moduleStatic: {
        config: globalConfig,
    },

    pinmuxRequirements,
    updateDotDataBase,
    modules: Common.autoForceModules(["config", "sysctl"]),
};


exports = outputxbarModule;
