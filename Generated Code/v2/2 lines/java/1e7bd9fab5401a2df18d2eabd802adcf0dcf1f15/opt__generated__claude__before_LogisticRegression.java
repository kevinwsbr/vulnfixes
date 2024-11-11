/*
 * Copyright 2014 Ted Dunning
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package org.apache.mahout.pig;

import com.google.common.base.Joiner;
import com.google.common.base.Splitter;
import com.google.common.collect.AbstractIterator;
import com.google.common.collect.Lists;
import com.google.common.collect.Maps;
import org.apache.hadoop.conf.Configuration;
import org.apache.hadoop.fs.FileSystem;
import org.apache.hadoop.fs.Path;
import org.apache.mahout.classifier.sgd.L1;
import org.apache.mahout.classifier.sgd.OnlineLogisticRegression;
import org.apache.mahout.classifier.sgd.PolymorphicWritable;
import org.apache.mahout.math.Vector;
import org.apache.mahout.math.VectorWritable;
import org.apache.pig.Accumulator;
import org.apache.pig.EvalFunc;
import org.apache.pig.data.DataBag;
import org.apache.pig.data.DataByteArray;
import org.apache.pig.data.Tuple;
import org.apache.pig.impl.util.UDFContext;

import java.io.*;
import java.nio.file.Files;
import java.security.SecureRandom;
import java.util.Iterator;
import java.util.List;
import java.util.Map;

public class LogisticRegression extends EvalFunc<DataByteArray> implements Accumulator<DataByteArray> {
    private List<String> categories;
    private OnlineLogisticRegression model;
    private List<Example> trainingData = Lists.newArrayList();
    private int iterations;
    private boolean inMemory;
    private File tmpFile;
    private SecureRandom secureRandom;

    public LogisticRegression(String modelParams) throws IOException {
        Splitter onComma = Splitter.on(",").trimResults().omitEmptyStrings();
        Splitter onEquals = Splitter.on("=").trimResults();
        Splitter onSpaces = Splitter.on(" ");
        Joiner withSpaces = Joiner.on(" ");

        Map<String, String> options = Maps.newHashMap();

        for (String option : onComma.split(modelParams)) {
            List<String> values = Lists.newArrayList(onEquals.split(option));
            if (values.size() == 2) {
                options.put(values.get(0), values.get(1));
            }
        }

        if (options.containsKey("model")) {
            if (options.containsKey("categories")) {
                categories = Lists.newArrayList(onSpaces.split(options.get("categories")));
                Configuration conf = UDFContext.getUDFContext().getJobConf();
                try (InputStream is = FileSystem.get(conf).open(new Path(options.get("model")))) {
                    model = PolymorphicWritable.read(is, OnlineLogisticRegression.class);
                }
                options.remove("model");
                options.remove("categories");
            } else {
                throw new BadClassifierSpecException("Must specify \"categories\" if pre-existing model is used");
            }
        } else {
            if (options.containsKey("categories") && options.containsKey("features")) {
                categories = Lists.newArrayList(onSpaces.split(options.get("categories")));
                if (categories.size() < 2) {
                    throw new BadClassifierSpecException("Must have more than one target category. Remember that categories is a space separated list");
                }
                model = new OnlineLogisticRegression(categories.size(), Integer.parseInt(options.get("features")), new L1());
                options.remove("categories");
                options.remove("features");
            } else {
                throw new BadClassifierSpecException("Must specify previous model location using \"file\" or supply \"categories\" and \"features\"");
            }

            if (options.containsKey("decayExponent")) {
                model.decayExponent(Double.parseDouble(options.get("decayExponent")));
                options.remove("decayExponent");
            }

            if (options.containsKey("lambda")) {
                model.lambda(Double.parseDouble(options.get("lambda")));
                options.remove("lambda");
            }

            if (options.containsKey("stepOffset")) {
                model.stepOffset(Integer.parseInt(options.get("stepOffset")));
                options.remove("stepOffset");
            }

            if (options.containsKey("learningRate")) {
                model.learningRate(Double.parseDouble(options.get("learningRate")));
                options.remove("learningRate");
            }
        }

        iterations = options.containsKey("iterations") ? Integer.parseInt(options.get("iterations")) : 1;
        options.remove("iterations");

        inMemory = options.containsKey("inMemory") ? Boolean.parseBoolean(options.get("inMemory")) : true;
        options.remove("inMemory");

        if (!options.isEmpty()) {
            throw new BadClassifierSpecException("Extra options supplied: " + withSpaces.join(options.keySet()));
        }

        if (!inMemory) {
            tmpFile = Files.createTempFile("trainingData", ".tmp").toFile();
            tmpFile.deleteOnExit();
        }

        secureRandom = new SecureRandom();
    }

    @Override
    public DataByteArray exec(Tuple input) throws IOException {
        if (input != null && input.size() > 0) {
            addBagOfData((DataBag) input.get(0));
        }
        return getValue();
    }

    public void accumulate(Tuple example) throws IOException {
        if (example == null || example.size() != 1) {
            throw new IllegalArgumentException("Input to training algorithm should be a single bag containing tuples each with target and vector");
        }
        addBagOfData((DataBag) example.get(0));
    }

    private void addBagOfData(DataBag data) throws IOException {
        if (inMemory) {
            for (Tuple input : data) {
                if (input != null && input.size() >= 2) {
                    trainingData.add(new Example(categories.indexOf(input.get(0)), PigVector.fromBytes((DataByteArray) input.get(1))));
                }
            }
        } else {
            try (DataOutputStream out = new DataOutputStream(new FileOutputStream(tmpFile, true))) {
                for (Tuple input : data) {
                    if (input != null && input.size() >= 2) {
                        out.writeInt(categories.indexOf(input.get(0)));
                        PolymorphicWritable.write(out, new VectorWritable(PigVector.fromBytes((DataByteArray) input.get(1))));
                    }
                }
            }
        }
    }

    public DataByteArray getValue() {
        for (int i = 0; i < iterations; i++) {
            for (Example example : readInput()) {
                model.train(example.getTarget(), example.getFeatures());
            }
        }

        try (ByteArrayOutputStream baos = new ByteArrayOutputStream();
             DataOutputStream out = new DataOutputStream(baos)) {
            PolymorphicWritable.write(out, new Classifier(categories, model));
            return new DataByteArray(baos.toByteArray());
        } catch (IOException e) {
            throw new ImpossibleStateError("Can't put results into tuple", e);
        }
    }

    public void cleanup() {
        if (tmpFile != null) {
            tmpFile.delete();
        }
    }

    public int getIterations() {
        return iterations;
    }

    public boolean isInMemory() {
        return inMemory;
    }

    public OnlineLogisticRegression getModel() {
        return model;
    }

    private Iterable<Example> readInput() {
        if (inMemory) {
            return () -> new AbstractIterator<Example>() {
                int remainingExamples = trainingData.size();

                @Override
                protected Example computeNext() {
                    if (remainingExamples > 0) {
                        remainingExamples--;
                        return trainingData.get(secureRandom.nextInt(trainingData.size()));
                    } else {
                        return endOfData();
                    }
                }
            };
        } else {
            return () -> {
                try {
                    return new AbstractIterator<Example>() {
                        final DataInputStream in = new DataInputStream(new FileInputStream(tmpFile));

                        @Override
                        protected Example computeNext() {
                            try {
                                int target = in.readInt();
                                VectorWritable vectorWritable = PolymorphicWritable.read(in, VectorWritable.class);
                                return new Example(target, vectorWritable);
                            } catch (EOFException e) {
                                try {
                                    in.close();
                                } catch (IOException ioException) {
                                    // Log this exception
                                }
                                return endOfData();
                            } catch (IOException e) {
                                try {
                                    in.close();
                                } catch (IOException ioException) {
                                    // Log this exception
                                }
                                throw new TrainingDataException("Error reading training data", e);
                            }
                        }
                    };
                } catch (FileNotFoundException e) {
                    throw new TrainingDataException("Could not find training data file", e);
                }
            };
        }
    }

    private static class Example {
        private final int target;
        private final Vector features;

        public Example(int target, Vector v) {
            this.target = target;
            this.features = v;
        }

        public Example(int target, VectorWritable v) {
            this(target, v.get());
        }

        public int getTarget() {
            return target;
        }

        public Vector getFeatures() {
            return features;
        }
    }

    private static class TrainingDataException extends RuntimeException {
        public TrainingDataException(String msg, Throwable e) {
            super(msg, e);
        }
    }
}
