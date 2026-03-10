/*
 * Copyright (c) 2025 Texas Instruments Incorporated - http://www.ti.com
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
 *  ======== Timer.js ========
 */

"use strict";

let common = system.getScript("/common");
let soc = system.getScript(`/soc/${common.getSocName()}/drivers`);
let timerConfigOptions = system.getScript("/driverlib/device_driverlib_peripherals/"+common.getSocName()+"/dl_timer.js");

const EmptyTimerProfile = {
    timerClkDiv: "DL_TIMER_CLOCK_DIVIDE_1",
    timerClkPrescale: 1,
    timerPeriod: 0,
    timerStartTimer: false,
    interrupts: [],
    event1ControllerInterruptEn: [],
    event2ControllerInterruptEn: [],
};

const TimerProfiles = [
    {
        name                : "count_rising_edges",
        timerClkPrescale    : 1,
        // Period = 9
        timerPeriod         : 10,
        triggerSelect       : "base",
        edgeDetection       : "DL_TIMER_COMPARE_EDGE_DETECTION_MODE_RISING",
        ccIndex             : 0,
        inputInvMode        : false,
        timerStartTimer     : false,
        interrupts          : ["DL_TIMER_INTERRUPT_CC0_DN_EVENT"],
    },
];

let ccIndexOptions = [
    { name: 0, displayName: "Compare Channel 0" },
    { name: 1, displayName: "Compare Channel 1" },
];

let config = [
    common.addNameConfig("/drivers/timer", "TIMER_"),
    /* Show selected peripheral below instance name */
    {
        name: "selectedInstance",
        displayName: "Selected Peripheral",
        default: "",
        longDescription: `Refer to the PinMux section for peripheral selection. Chosen instance name is not indicative of active peripheral.`,
        getValue: (inst) => {
            let solution = "";
            try{
                solution = inst.peripheral.$solution.peripheralName;
            }catch (e) {
                // do nothing
            }
            return solution;
        }
    },
    {
        name: "GROUP_QUICK_PROFILE",
        displayName: "Quick Profiles",
        description: "",
        collapsed: false,
        config: [
            {
                name: "profile",
                displayName: "Timer Profiles",
                description: "Pre-defined profiles for typical TIMER configurations",
                longDescription: `
The TIMER module is a set of general purpose timers
that can be used to generate events or PWM output signals at specific time
intervals. The module allows the use of TIMG4 and TIMG12 instances. A
specific instance can be selected in the PinMux Section, or one can be solved
for based on the given capabilities
* **TIMG4**:
    * 16-bit counter with 8-bit prescaler
* **TIMG12**:
    * 32-bit counter without a prescaler

The Quick Profile Options are:
* **Count 10 Rising Edges**:
    * Configures timer in edge count mode to detect 10 rising edges
    * Using BUSCLK/1/1
    * Number of edges to detect set to 10
    * Compare trigger configuration set to external pin
    * Edge detection mode set to rising
    * Input channel set to compare channel 0
    * Channel 0 compare down event interrupt enabled
* **Custom**:
    * Allows custom configuration
`,
                default: "CUSTOM",
                options: [
                    { name: "CUSTOM", displayName: "Custom" },
                    { name: "count_rising_edges", displayName: "Count 10 rising edges"}
                ],
                onChange: onChangeTimerProfile
            }
        ]
    },
    {
        name: "GROUP_BASIC",
        displayName: "Basic Configuration",
        description: "",
        longDescription: "",
        collapsed: false,
        config: [
            {
                name: "GROUP_CLOCK",
                displayName: "Clock Configuration",
                description: "",
                longDescription: "Configures Timer clock source, divider and prescaler",
                collapsed: false,
                config: [
                    {
                        name        : "timerClkDiv",
                        displayName : 'Timer Clock Divider',
                        description : 'Timer Clock Divider',
                        hidden      : false,
                        default     : "DL_TIMER_CLOCK_DIVIDE_1",
                        options     : timerConfigOptions.DL_TIMER_CLOCK_DIVIDE,
                        onChange    : onChangeSetCustomProfile
                    },
                    {
                        name        : "timerClockSourceCalculated",
                        displayName : "Calculated Timer Clock Source",
                        description : 'Calculated Timer Clock Source in Hz',
                        hidden      : false,
                        getValue    : (inst) => getTimerClockSourceFreq(inst),
                        default     : 0
                    },
                    {
                        name        : "timerClkPrescale",
                        displayName : 'Timer Clock Prescaler',
                        description : 'Timer Clock Prescaler',
                        hidden      : false,
                        isInteger   : true,
                        default     : 1,
                        range       : [1, 256],
                        onChange    : onChangeSetCustomProfile
                    },
                    {
                        name: "GROUP_CLOCK_CAL",
                        displayName: "Calculated Timer Clock Values",
                        description: "",
                        collapsed: false,
                        config:
                        [
                            {
                                name: "timerClockFreqNum",
                                displayName : 'Timer Clock Frequency',
                                description : 'Timer Clock Frequency',
                                hidden: true,
                                default: 0,
                                getValue: getTimerClockFreq,
                            },
                            {
                                name: "timerClockFreqStr",
                                displayName : 'Timer Clock Frequency',
                                description : 'Timer Clock Frequency',
                                longDescription:
`
This is the clock frequency that is seen by the timer count register. It is after the input clock has been
divided and prescaled.\n
Timer Clock Frequency calculation: timerClkFreq = (timerClkSrc / (timerClkDiv \* timerClkPrescale))\n
ex.\n
Timer clock sourced by BUSCLK running at 32000000 Hz\n
Timer clock source divider set to 2\n
Timer clock prescale set to 4\n
        timerClkFreq = (timerClkSrc / (timerClkDivRatio * timerClkPrescale))\n
        4000000 Hz = 16000000 Hz / (2 * 4)\n
`,
                                readOnly: true,
                                hidden: false,
                                default: "0 Hz",
                                getValue: getTimerClockFreqStr,
                            },
                            {
                                name: "timerPeriodRangeStr",
                                displayName : 'Timer Period Range And Resolution',
                                description : 'Range and Resolution of currently selected Timer instance',
                                longDescription: 'Take into account if selected Timer instance has a 16-bit or 32-bit counter.',
                                readOnly: true,
                                hidden: false,
                                default: "0 Hz",
                                getValue: getTimerResolutionStr,
                            },
                        ]
                    },
                    {
                        name: "timerClockFreq",
                        hidden: true,
                        default: 0,
                        getValue: getTimerClockFreq,
                    },
                ]
            },
            {
                name        : "timerPeriod",
                displayName : 'Number of Edges to Detect',
                description : 'Number of Edges to Detect',
                longDescription: ``,
                hidden      : false,
                default     : 0,
                onChange    : onChangeSetCustomProfile
            },
            {
                name        : "timerStartTimer",
                displayName : 'Start Timer',
                description : 'Start Timer',
                longDescription: `When selected, the timer starts detecting
                edges after timer is initialized. Otherwise, the timer will start
                detecting edges after the application calls DL_TimerX_startCounter.`,
                hidden      : false,
                default     : false,
                onChange    : onChangeSetCustomProfile
            },
            {
                name: "GROUP_COMPARE_CONFIG",
                displayName: "Compare Configuration",
                description: "",
                longDescription: "",
                collapsed: false,
                config: [
                    {
                        name        : "triggerSelect",
                        displayName : "Compare Trigger Configuration",
                        description : '',
                        longDescription: `
The Capture Mode Options are:
* **External Pin:**  Configure timer in edge count using a timer input channel
as input source.
* **Event Trigger:** Configure timer in edge count using a trigger from EVENT as input source.
                        `,
                        hidden      : false,
                        default     : "base",
                        options     : [
                            {name: "base", displayName: "External Pin"},
                            {name: "Trigger", displayName: "Event Trigger"},
                        ],
                        onChange    : (inst,ui) =>
                        {
                            ui.edgeDetection.hidden = (inst.triggerSelect != "base");
                            /* Trigger Capture does not support input channel or filtering */
                            ui.ccIndex.hidden     = (inst.triggerSelect == "Trigger");
                            ui.inputInvMode.hidden     = (inst.triggerSelect == "Trigger");
                            ui.inputFilter.hidden = (inst.triggerSelect == "Trigger");
                            ui.filteringMode.hidden = (inst.triggerSelect == "Trigger" || !inst.inputFilter);
                            ui.filterPeriod.hidden = (inst.triggerSelect == "Trigger" || !inst.inputFilter);

                            onChangeSetCustomProfile(inst,ui);
                        }
                    },
                    {
                        name        : "inputFilter",
                        displayName : "Enable Input Glitch Filtering",
                        description : `Allows Consecutive period or Voting input glitch filter`,
                        longDescription : `\n
Allows user to enable input glitch filter options:\n
* **Consecutive period count:** The input must be at a specific logic level for
the period defined by \"Filter Period\" before it is passed to the filter output.\n
* **Voting:** The filter ignores one clock of opposite logic over the selected
\"Filter Period\".`,
                        hidden      : false,
                        default     : false,
                        onChange    : (inst,ui) => {
                            ui.filteringMode.hidden = (!inst.inputFilter);
                            ui.filterPeriod.hidden = (!inst.inputFilter);
                            onChangeSetCustomProfile(inst,ui);
                        },
                    },
                    {
                        name: "GROUP_INPUT_FILTER",
                        displayName: "Input Filter Configuration",
                        description: "",
                        longDescription: "",
                        collapsed: false,
                        config: [
                            // cpv - DL_TIMER_CC_INPUT_FILT_CPV
                            {
                                name        : "filteringMode",
                                displayName : "Filtering Mode",
                                description : '',
                                hidden      : true,
                                default     : "DL_TIMER_CC_INPUT_FILT_CPV_CONSEC_PER",
                                options     : timerConfigOptions.DL_TIMER_CC_INPUT_FILT_CPV,
                                onChange    : onChangeSetCustomProfile,
                            },
                            // fp - DL_TIMER_CC_INPUT_FILT_FP
                            {
                                name        : "filterPeriod",
                                displayName : "Filter Period",
                                description : '',
                                hidden      : true,
                                default     : "DL_TIMER_CC_INPUT_FILT_FP_PER_3",
                                options     : timerConfigOptions.DL_TIMER_CC_INPUT_FILT_FP,
                                onChange    : onChangeSetCustomProfile,
                            },
                        ]
                    },
                    // DL_TIMER_COMPARE_MODE compareMode
                    {
                        name        : "compareMode",
                        displayName : "Compare Mode",
                        description : 'Selects compare mode.',
                        hidden      : false,
                        default     : "DL_TIMER_COMPARE_MODE_EDGE_COUNT",
                        options     : timerConfigOptions.DL_TIMER_COMPARE_MODE,
                    },
                    // DL_TIMER_EDGE_DETECTION_MODE edgeCaptMode
                    {
                        name        : "edgeDetection",
                        displayName : "Edge Detection Mode",
                        description : 'Edge detection modes supported in compare mode.',
                        hidden      : false,
                        default     : "DL_TIMER_COMPARE_EDGE_DETECTION_MODE_RISING",
                        options     : timerConfigOptions.DL_TIMER_COMPARE_EDGE_DETECTION_MODE,
                        onChange    : onChangeSetCustomProfile,
                    },
                    // DL_TIMER_INPUT_CHAN inputChan
                    {
                        name        : "ccIndex",
                        displayName : "Input Channel",
                        description : 'Selects timer input channel used for compare mode',
                        hidden      : false,
                        default: 0,
                        options: ccIndexOptions,
                        onChange    : onChangeSetCustomProfile,
                    },
                    // DL_TIMER_CC_INPUT_INV inputInvMode
                    {
                        name        : "inputInvMode",
                        displayName : "Invert Input",
                        description : 'Specifies if timer input should be inverted',
                        hidden      : false,
                        default     : false,
                        onChange    : onChangeSetCustomProfile,
                    },
                ]
            },
        ]
    },
    {
        name: "interruptsConfig",
        displayName: "Interrupts Configuration",
        collapsed: true,
        config: [
            {
                name: "interrupts",
                displayName: "Enable Interrupts",
                description: "Specifies which interrupts are to be enabled",
                longDescription: `Specifies the timer interrupts will be triggered`,
                default: [],
                options: timerConfigOptions.DL_TIMER_INTERRUPT,
                minSelections: 0,
                onChange: onChangeInterrupts,
            },
            {
                name        : "registerInterrupt",
                displayName : "Register Interrupt In The Core",
                default     : false
            }
        ]
    },
    {
        name: "eventConfig",
        displayName: "Event Configuration",
        longDescription: `Specifies the Timer Events that are to trigger an Event Condition and where the events are to be published`,
        collapsed: true,
        config: [
            {
                name: "event1ControllerInterruptEn",
                displayName: "Event 1 Enable Controller Interrupts",
                description: "Determines the Timer Events that will trigger an Event 1 condition",
                longDescription: `Selects all possible timer Events that will create an Event 1 condition`,
                hidden: true,
                default: [],
                options: timerConfigOptions.DL_TIMER_EVENT,
                minSelections: 0
            },
            {
                name: "event2ControllerInterruptEn",
                displayName: "Event 2 Enable Controller Interrupts",
                description: "Determines the Timer Events that will trigger an Event 2 condition",
                longDescription: `Selects all possible timer Events that will create an Event 2 condition`,
                hidden: true,
                default: [],
                options: timerConfigOptions.DL_TIMER_EVENT,
                minSelections: 0
            }
        ]
    },
]

/* Add Pinmux Peripheral Configuration group */
config = config.concat(common.getGPIOGroupConfig());

/************************* Profile functions *******************************/
function onChangeTimerProfile(inst, ui) {
    if(inst.profile !== "CUSTOM") {
        // matches name shorthand
        let selectedProfile = _.filter(TimerProfiles, ['name', inst.profile]);
        if(selectedProfile.length === 1){
            // assigns the empty profile with the selected profile on top
            Object.assign(inst, EmptyTimerProfile,
                _.pickBy(selectedProfile[0], (_,key) => key !== 'name'));

        } else {
            throw `profileError`;
        }
    }
}

/************************* Basic onChange functions *******************************/
function onChangeSetCustomProfile(inst, ui) {
    inst.profile = "CUSTOM";
}

/************************* Interrupt onChange functions *******************************/
function onChangeInterrupts(inst,ui)
{
    onChangeSetCustomProfile(inst, ui);
}

/************************* General functions **********************************/
function getTimerClockSourceFreq(inst) {

    let timerClockFreq = common.getBUSCLKFreq("TIMER");

    timerClockFreq = timerClockFreq / inst.timerClkDiv.slice(-1);

    return timerClockFreq;
}

function getTimerClockFreq(inst,ui)
{
    let timerClkFreq = common.getBUSCLKFreq("TIMER");;
    let timerDivider = inst.timerClkDiv.slice(-1);
    let timerPrescaler;

    if(isHighResolutionCapable(inst)){
        timerPrescaler = 1;
    }else{
        timerPrescaler = (inst.timerClkPrescale);
    }

    timerClkFreq = (timerClkFreq / (timerDivider * timerPrescaler));

    return timerClkFreq;

}

function getTimerCountBitRes(inst,ui)
{
    let bitRes;

    if(isHighResolutionCapable(inst))
    {
        bitRes = 32;
    }else{
        bitRes = 16;
    }

    return bitRes;
}

function isHighResolutionCapable(inst)
{
    try{
        return (inst.peripheral.$solution.peripheralName.match("TIMG12") !==  null);
    }catch (e) {
        return false
    }
}

function getTimerClockFreqStr(inst,ui)
{
    let freq = getTimerClockFreq(inst,ui);
    let freqStr = common.getUnitPrefix(freq);

    return freqStr.str + "Hz";
}

function getTimerResolutionStr(inst,ui)
{
    let resolution;
    let timerFreq;

    timerFreq = getTimerClockFreq(inst,ui);

    resolution  = common.getUnitPrefix( 1 / timerFreq);

    let str = "resolution of " + resolution.str + "s";
    return str;
}

function moduleInstances(inst)
{
    let components = [];
    let timerConfig = [false, false];

    if(inst.registerInterrupt) {
        components.push(
            {
                moduleName  : "drivers/interrupt",
                name        : "timerCompareInt",
                displayName : "Timer Compare Interrupt",
                collapsed   : false,
                group       : "GROUP_INTERRUPTS",
                requiredArgs : {
                    $name                   : inst.$name + "_INT",
                    pinmuxPeripheral        : true,
                    pinmuxPeripheralIntName : "#_INT"
                },
            }
        )
    }

    if(inst.triggerSelect != "Trigger"){
        timerConfig[inst.ccIndex] = true;
    }

    /* CCP0 */
    common.pushGPIOConfigInstAlt(inst, components,   timerConfig[0],    "ccp0Pin",
    "C0", "Capture/Compare Pin 0",
    "INPUT");
    /* CCP1 */
    common.pushGPIOConfigInstAlt(inst, components,   timerConfig[1],    "ccp1Pin",
    "C1", "Capture/Compare Pin 1",
    "INPUT");

    return components;
}

/*
 *  ======== validate ========
 *  Validate this inst's configuration
 *
 *  param inst       - module instance to be validated
 *  param validation - object to hold detected validation issues
 */
function validate(inst, validation)
{
    if(inst.timerClockFreq == 0)
    {
        let str = "Clock Source not properly initialized in SYSCTL";
        validation.logError(str, inst, "timerClockFreq");
    }

    // Validate number of edges
    if(inst.timerPeriod > (Math.pow(2,getTimerCountBitRes(inst)))){
        validation.logError("Valid number of edge is between [0,"+(Math.pow(2,getTimerCountBitRes(inst)) - 1).toString()+"]", inst,"timerPeriod")
    }
}

/*  ======== pinmuxRequirements ========
 *  Returns peripheral pin requirements of the specified instance
 *
 *  param inst    - a fully configured PWM instance
 *
 *  returns req[] - an array of pin requirements needed by inst
 */
function pinmuxRequirements(inst)
{
    let allResources = [
        {
            name: "ccp0Pin",
            displayName: "Capture/Compare Pin 0",
            interfaceNames: ["CCP0"],
        },
        {
            name: "ccp1Pin",
            displayName: "Capture/Compare Pin 1",
            interfaceNames: ["CCP1"],
        }
    ];

    let timer = {
        name: "peripheral",
        displayName: "Compare Timer Peripheral",
        interfaceName: "TIMER",
        resources: allResources,
        signalTypes: {
            ccp0Pin: ["CCP0"],
            ccp1Pin: ["CCP1"],
        },
    };

    return ([timer]);
}

/*
 *  ===================== Timer Compare MODULE ===========================
 *  Define the Timer Compare properties and methods
 */
let timer_compare_module = {
    displayName: "TIMER-COMPARE",
    description: "Timer Compare Module",
    //TBD: Add long description with image
    defaultInstanceName: "APP_TIMER_COMPARE_",
    config: config,

    pinmuxRequirements: pinmuxRequirements,

    validate: validate,

    modules: common.autoForceModules(["config", "sysctl"]),

    /* override device-specific templates */
    templates: {
        configc: "/drivers/timer/"+soc.getDriverVer("timer")+"/dl_timer_compare_config.c.xdt",
        configh: "/drivers/timer/"+soc.getDriverVer("timer")+"/dl_timer_compare_config.h.xdt",
        Call: true,
        Reset: true,
        Power: true,
        Pinmux: true,
        Function: true,
    },

    moduleInstances
};

exports = timer_compare_module;