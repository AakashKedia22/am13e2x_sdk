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
 *  ======== pwmxbar.syscfg.js ========
 */
"use strict";

let Common = system.getScript("/common");
let soc = system.getScript(`/soc/${Common.getSocName()}/drivers`);
let xbar_options = system.getScript(`/driverlib/device_driverlib_peripherals/${Common.getSocName()}/dl_xbar.js`);

/* Intro splash on GUI */
let longDescription = "The PWM X-BAR brings signals to the MCPWM modules. Specifically, the PWM X-BAR is connected to the Trip Zone module (TZ) of each MCPWM module for actions such as tripping of PWMs"

let noPrefixOptions = xbar_options.DL_XBAR_PWMXBARSource.map(x=> ({name: x.name, displayName: x.name.replace("DL_XBAR_PWM_", "")}));

let config = [
    {
        name        : "tripInput",
        displayName : "Trip Input",
        description : 'Which Trip input is configured to be sourced from the muxes.',
        hidden      : false,
        default     : xbar_options.DL_XBAR_TripNum[0].name,
        options     : xbar_options.DL_XBAR_TripNum,
    },
    {
        name        : "tzNum",
        displayName : "TZ Signal Connected",
        description : "TZ Signals are used in MCPWM Trip Zone",
        default     : "",
        getValue    : (inst) => {
            return inst.tripInput.replace("DL_XBAR_TRIP","TZ")
        }
    },
    {
        name         : "sourceSignals",
        displayName  : "Input Source Signals",
        default      : [],
        minSelections: 0,
        options      : noPrefixOptions,
        description  : "This determines the output of the xbar",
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
    var usedInsts = inst.$module.$instances.map(x=>x.tripInput);

    var duplicatesResult = Common.findDuplicates(usedInsts)

    if(duplicatesResult.duplicates.includes(inst.tripInput)) {
        validation.logError(
            "This instance is already in use!", inst, "tripInput");
    }
}

function updateDotDataBase(mod, dataBase) {
    for(let inst of mod.$instances) {
        let xbarName      = inst.tripInput.replace("DL_XBAR_TRIP","PWMXBAR")
        let syscfgName    = inst.$name
        let sourceSignals = inst.sourceSignals.map(x=> x.replace("DL_XBAR_PWM_",""))
        let invert        = inst.invertMode
        let tzName        = inst.tripInput.replace("DL_XBAR_TRIP","TZ")

        dataBase.addXBAR(xbarName, syscfgName)
        for(let signal of sourceSignals){
            dataBase.addSignal(signal)
        }
        dataBase.addConnection("{" + sourceSignals.join(" ") + "}", xbarName)
        dataBase.addConnection(xbarName, tzName, invert ? "Invert" : "")
    }
}

function pinmuxRequirements(inst)
{
}

var pwmxbarModule = {
    displayName: "PWMXBAR",
    description: "PWM XBAR",
    defaultInstanceName: "APP_PWMXBAR_",
    longDescription: longDescription,

    maxInstances: xbar_options.DL_XBAR_TripNum.length,
    config: config,
    validate:  onValidate,
    templates: {
        configc : "/drivers/pwmxbar/"+ soc.getDriverVer("pwmxbar") + "/dl_pwmxbar_config.c.xdt",
        configh : "/drivers/pwmxbar/"+ soc.getDriverVer("pwmxbar") + "/dl_pwmxbar_config.h.xdt",
        Call: true,
        Reset: true,
        Power: true,
        Pinmux: true,
        Function: true
    },

    moduleStatic: {
        config: globalConfig,
    },

    updateDotDataBase,
    modules: Common.autoForceModules(["config", "sysctl"]),
};


exports = pwmxbarModule;
