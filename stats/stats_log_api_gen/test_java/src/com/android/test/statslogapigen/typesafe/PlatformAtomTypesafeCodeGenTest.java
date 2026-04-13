/*
* Copyright (C) 2026 The Android Open Source Project
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*      http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*/

package com.android.test.statslogapigen.typesafe;

import static com.google.common.truth.Truth.assertThat;

import android.frameworks.stats.AnnotationId;
import android.frameworks.stats.VendorAtom;

import android.util.StatsEvent;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.junit.runners.JUnit4;

import com.android.test.statslogapigen.typesafe.TestTypeSafeAtomsLog.*;

/**
 * Runs the stats-log-api-gen tests for vendor atoms java generated code
 */
@RunWith(JUnit4.class)
public class PlatformAtomTypesafeCodeGenTest {

    /**
     * Tests Java auto generated code for specific atom contains proper ids
     */
    @Test
    public void testAtomIdConstantsGeneration() throws Exception {
        assertThat(BleScanStateChanged.sAtomId).isEqualTo(2);
        assertThat(WakelockStateChanged.sAtomId).isEqualTo(10);
        assertThat(TestAtomReported.sAtomId).isEqualTo(205);
    }

    /**
     * Tests Java auto generated code for specific atom contains proper enums
     */
    @Test
    public void testAtomEnumConstantsGeneration() throws Exception {
        assertThat(BleScanStateChanged.OFF).isEqualTo(0);
        assertThat(BleScanStateChanged.ON).isEqualTo(1);
        assertThat(BleScanStateChanged.RESET).isEqualTo(2);

        assertThat(TestAtomReported.UNKNOWN).isEqualTo(0);
        assertThat(TestAtomReported.OFF).isEqualTo(1);
        assertThat(TestAtomReported.ON).isEqualTo(2);
    }

    @Test
    public void testAtomBleScanStateChangedWrite() throws Exception {
        BleScanStateChanged atom = new BleScanStateChanged();
        atom.setAttributionNode(1, "tag");
        atom.setState(BleScanStateChanged.ON);
        atom.setIsFiltered(false);
        atom.setIsFirstMatch(false);
        atom.setIsOpportunistic(false);
        atom.write();
    }

    @Test
    public void testAtomBleScanStateChangedBuilderWrite() throws Exception {
        new BleScanStateChanged()
                .setAttributionNode(1, "tag")
                .setState(BleScanStateChanged.ON)
                .setIsFiltered(false)
                .setIsFirstMatch(false)
                .setIsOpportunistic(false)
                .write();
    }

    @Test
    public void testPulledAtomTemperatureBuild() throws Exception {
        Temperature atom = new Temperature();
        atom.setSensorLocation(Temperature.TEMPERATURE_TYPE_GPU);
        atom.setSensorName("sensor_name");
        atom.setTemperatureDeciCelsius(20);
        atom.setSeverity(Temperature.SEVERE);
        StatsEvent result = atom.build();
    }

    @Test
    public void testPulledAtomTemperatureBuilderBuild() throws Exception {
        StatsEvent result = new Temperature()
                .setSensorLocation(Temperature.TEMPERATURE_TYPE_GPU)
                .setSensorName("sensor_name")
                .setTemperatureDeciCelsius(20)
                .setSeverity(Temperature.SEVERE)
                .build();
    }

    @Test
    public void testAtomSettersGettersWrite() throws Exception {
        TestAtomReported atom = new TestAtomReported();

        int[] uids = { 1234, 5678 };
        String[] tags = { "tag1", "tag2" };
        atom.setAttributionChain(uids, tags);
        assertThat(atom.getAttributionChainUids()).isEqualTo(uids);
        assertThat(atom.getAttributionChainTags()).isEqualTo(tags);

        atom.setState(TestAtomReported.ON);
        assertThat(atom.getState()).isEqualTo(TestAtomReported.ON);

        atom.setIntField(42);
        assertThat(atom.getIntField()).isEqualTo(42);

        atom.setLongField(123456789L);
        assertThat(atom.getLongField()).isEqualTo(123456789L);

        atom.setFloatField(3.14f);
        assertThat(atom.getFloatField()).isEqualTo(3.14f);

        atom.setStringField("test_string");
        assertThat(atom.getStringField()).isEqualTo("test_string");

        atom.setBooleanField(true);
        assertThat(atom.getBooleanField()).isTrue();

        byte[] bytes = { 1, 2, 3, 4 };
        atom.setBytesField(bytes);
        assertThat(atom.getBytesField()).isEqualTo(bytes);

        int[] repeatedInts = { 1, 2, 3 };
        atom.setRepeatedIntField(repeatedInts);
        assertThat(atom.getRepeatedIntField()).isEqualTo(repeatedInts);

        long[] repeatedLongs = { 1L, 2L, 3L };
        atom.setRepeatedLongField(repeatedLongs);
        assertThat(atom.getRepeatedLongField()).isEqualTo(repeatedLongs);

        float[] repeatedFloats = { 1.1f, 2.2f, 3.3f };
        atom.setRepeatedFloatField(repeatedFloats);
        assertThat(atom.getRepeatedFloatField()).isEqualTo(repeatedFloats);

        String[] repeatedStrings = { "str1", "str2", "str3" };
        atom.setRepeatedStringField(repeatedStrings);
        assertThat(atom.getRepeatedStringField()).isEqualTo(repeatedStrings);

        boolean[] repeatedBooleans = { true, false, true };
        atom.setRepeatedBooleanField(repeatedBooleans);
        assertThat(atom.getRepeatedBooleanField()).isEqualTo(repeatedBooleans);

        int[] repeatedEnums = { TestAtomReported.ON, TestAtomReported.OFF };
        atom.setRepeatedEnumField(repeatedEnums);
        assertThat(atom.getRepeatedEnumField()).isEqualTo(repeatedEnums);
    }

    @Test
    public void testTestAtomReportedDefaultValuesWrite() throws Exception {
        TestAtomReported atom = new TestAtomReported();

        assertThat(atom.getAttributionChainUids()).isNull();
        assertThat(atom.getAttributionChainTags()).isNull();

        assertThat(atom.getState()).isEqualTo(TestAtomReported.OFF);

        assertThat(atom.getIntField()).isEqualTo(42);
        assertThat(atom.getLongField()).isEqualTo(4242424242424242L);
        assertThat(atom.getFloatField()).isEqualTo(4.20000f);
        assertThat(atom.getStringField()).isEqualTo("forty two");
        assertThat(atom.getBooleanField()).isTrue();
        assertThat(atom.getBytesField()).isNull();

        assertThat(atom.getRepeatedIntField()).isNull();
        assertThat(atom.getRepeatedLongField()).isNull();
        assertThat(atom.getRepeatedFloatField()).isNull();
        assertThat(atom.getRepeatedStringField()).isNull();
        assertThat(atom.getRepeatedBooleanField()).isNull();
        assertThat(atom.getRepeatedEnumField()).isNull();
    }
}
