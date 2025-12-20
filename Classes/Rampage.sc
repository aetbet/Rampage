RampageFuncGen : MultiOutUGen {
    *ar { |in = 0.0, trig = 0.0, rise = 0.1, fall = 0.1, shape = 0.0, cycle = 0.0|
        ^this.multiNew('audio', in.asAudioRateInput, trig.asAudioRateInput, rise, fall, shape, cycle)
    }

    init { |...theInputs|
        inputs = theInputs;
        ^this.initOutputs(4, rate);
    }
}

RampageLogic : MultiOutUGen {
    *ar { |inA = 0.0, inB = 0.0, bal = 0.5|
        ^this.multiNew('audio', inA.asAudioRateInput, inB.asAudioRateInput, bal)
    }

    init { |...theInputs|
        inputs = theInputs;
        ^this.initOutputs(3, rate);
    }
}


Rampage {
    *ar { |in=0.0, trig=0.0, rise=0.1, fall=0.1, shape=0.0, cycle=0.0|
        var inArr, trigArr, riseArr, fallArr, shapeArr, cycleArr, numChannels, results;
        
        inArr = if(in.isArray) { in } { [in] };
        trigArr = if(trig.isArray) { trig } { [trig] };
        riseArr = if(rise.isArray) { rise } { [rise] };
        fallArr = if(fall.isArray) { fall } { [fall] };
        shapeArr = if(shape.isArray) { shape } { [shape] };
        cycleArr = if(cycle.isArray) { cycle } { [cycle] };
        
        numChannels = [inArr, trigArr, riseArr, fallArr, shapeArr, cycleArr].collect(_.size).maxItem;

        results = numChannels.collect { |i|
            RampageFuncGen.ar(
                inArr.wrapAt(i),
                trigArr.wrapAt(i),
                riseArr.wrapAt(i),
                fallArr.wrapAt(i),
                shapeArr.wrapAt(i),
                cycleArr.wrapAt(i)
            )
        };
        
        if(numChannels == 1) {
            ^results[0]
        };
        
        ^[
            results.collect { |r| r[0] },
            results.collect { |r| r[1] },
            results.collect { |r| r[2] },
            results.collect { |r| r[3] }
        ]
    }

    *mix { |inA=0.0, inB=0.0, bal=0.5|
        var aArr, bArr, balArr, numChannels, results;
        
        aArr = if(inA.isArray) { inA } { [inA] };
        bArr = if(inB.isArray) { inB } { [inB] };
        balArr = if(bal.isArray) { bal } { [bal] };
        numChannels = [aArr, bArr, balArr].collect(_.size).maxItem;
        
        results = numChannels.collect { |i|
            RampageLogic.ar(
                aArr.wrapAt(i),
                bArr.wrapAt(i),
                balArr.wrapAt(i)
            )
        };
        
        if(numChannels == 1) {
            ^results[0]
        };
        
        ^[
            results.collect { |r| r[0] },
            results.collect { |r| r[1] },
            results.collect { |r| r[2] }
        ]
    }
}