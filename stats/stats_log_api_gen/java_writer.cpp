/*
 * Copyright (C) 2019, The Android Open Source Project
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

#include "java_writer.h"

#include <stdio.h>

#include <algorithm>

#include "Collation.h"
#include "java_writer_q.h"
#include "utils.h"

namespace android {
namespace stats_log_api_gen {

using std::to_string;

static int write_java_q_logger_class(FILE* out, const SignatureInfoMap& signatureInfoMap,
                                     const AtomDecl& attributionDecl) {
    fprintf(out, "\n");
    fprintf(out, "    // Write logging helper methods for statsd in Q and earlier.\n");
    fprintf(out, "    private static class QLogger {\n");

    write_java_q_logging_constants(out, "        ");

    // Print Q write methods.
    fprintf(out, "\n");
    fprintf(out, "        // Write methods.\n");
    write_java_methods_q_schema(out, signatureInfoMap, attributionDecl, "        ");

    fprintf(out, "    }\n");
    return 0;
}

// TODO(b/330817229): Get rid of these generated constants and inline the logic inside the generated
// write/buildStatsEvent methods. Also add @RequiresApi support for annotations added in S and
// earlier.
static void write_java_annotation_constants(FILE* out, const int minApiLevel) {
    fprintf(out, "    // Annotation constants.\n");

    const map<AnnotationId, AnnotationStruct>& ANNOTATION_ID_CONSTANTS =
            get_annotation_id_constants(ANNOTATION_CONSTANT_NAME_PREFIX);
    for (const auto& [id, annotation] : ANNOTATION_ID_CONSTANTS) {
        if (annotation.minApiLevel >= API_U) {  // we don't generate annotation constants for U+
            continue;
        }
        fprintf(out, "    @android.annotation.SuppressLint(\"InlinedApi\")\n");
        if (minApiLevel <= API_R) {
            fprintf(out, "    public static final byte %s =\n", annotation.name.c_str());
            fprintf(out, "            Build.VERSION.SDK_INT <= %s ?\n",
                    get_java_build_version_code(API_R).c_str());
            fprintf(out, "            %hhu : StatsLog.%s;\n", id, annotation.name.c_str());
        } else {
            fprintf(out, "    public static final byte %s = StatsLog.%s;\n",
                    annotation.name.c_str(), annotation.name.c_str());
        }
        fprintf(out, "\n");
    }

    fprintf(out, "\n");
}

static void write_annotation_set(FILE* out, const AnnotationSet& annotations,
                                 const string& fieldArgName, const string& methodPrefix,
                                 const string& methodSuffix) {
    const map<AnnotationId, AnnotationStruct>& ANNOTATION_ID_CONSTANTS =
            get_annotation_id_constants(ANNOTATION_CONSTANT_NAME_PREFIX);
    int resetState = -1;
    int defaultState = -1;
    for (const shared_ptr<Annotation>& annotation : annotations) {
        const auto& annotationConstant = ANNOTATION_ID_CONSTANTS.at(annotation->annotationId);
        const char* annotationConstantName = annotationConstant.name.c_str();
        const char* prefix = annotationConstant.minApiLevel >= API_U ? "StatsLog." : "";
        switch (annotation->type) {
            case ANNOTATION_TYPE_INT:
                if (ANNOTATION_ID_TRIGGER_STATE_RESET == annotation->annotationId) {
                    resetState = annotation->value.intValue;
                } else if (ANNOTATION_ID_DEFAULT_STATE == annotation->annotationId) {
                    defaultState = annotation->value.intValue;
                } else if (ANNOTATION_ID_RESTRICTION_CATEGORY == annotation->annotationId) {
                    fprintf(out, "        %saddIntAnnotation(%s%s%s,\n", methodPrefix.c_str(),
                            methodSuffix.c_str(), prefix, annotationConstantName);
                    fprintf(out, "                                       %s%s);\n", prefix,
                            get_restriction_category_str(annotation->value.intValue).c_str());
                } else {
                    fprintf(out, "        %saddIntAnnotation(%s%s%s, %d);\n", methodPrefix.c_str(),
                            methodSuffix.c_str(), prefix, annotationConstantName,
                            annotation->value.intValue);
                }
                break;
            case ANNOTATION_TYPE_BOOL:
                fprintf(out, "        %saddBooleanAnnotation(%s%s%s, %s);\n", methodPrefix.c_str(),
                        methodSuffix.c_str(), prefix, annotationConstantName,
                        annotation->value.boolValue ? "true" : "false");
                break;
            default:
                break;
        }
    }
    if (defaultState != -1 && resetState != -1) {
        const string& annotationConstant =
                ANNOTATION_ID_CONSTANTS.at(ANNOTATION_ID_TRIGGER_STATE_RESET).name;
        fprintf(out, "        if (%s == %d) {\n", fieldArgName.c_str(), resetState);
        fprintf(out, "            %saddIntAnnotation(%s%s, %d);\n", methodPrefix.c_str(),
                methodSuffix.c_str(), annotationConstant.c_str(), defaultState);
        fprintf(out, "        }\n");
    }
}

static void write_annotations(FILE* out, int argIndex,
                              const FieldNumberToAtomDeclSet& fieldNumberToAtomDeclSet) {
    const FieldNumberToAtomDeclSet::const_iterator fieldNumberToAtomDeclSetIt =
            fieldNumberToAtomDeclSet.find(argIndex);
    if (fieldNumberToAtomDeclSet.end() == fieldNumberToAtomDeclSetIt) {
        return;
    }
    const AtomDeclSet& atomDeclSet = fieldNumberToAtomDeclSetIt->second;
    for (const shared_ptr<AtomDecl>& atomDecl : atomDeclSet) {
        const string atomConstant = make_constant_name(atomDecl->name);
        fprintf(out, "        if (%s == code) {\n", atomConstant.c_str());
        const AnnotationSet& annotations = atomDecl->fieldNumberToAnnotations.at(argIndex);
        write_annotation_set(out, annotations, "arg" + to_string(argIndex), "builder.", "");
        fprintf(out, "        }\n");
    }
}

static int write_java_builder_method_call(FILE* out, java_type_t javaType, const string& argName,
                                          const string& attributionUidName,
                                          const string& attributionTagName, const string& indent) {
    switch (javaType) {
        case JAVA_TYPE_BOOLEAN:
            fprintf(out, "%s        builder.writeBoolean(%s);\n", indent.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_INT:
        case JAVA_TYPE_ENUM:
            fprintf(out, "%s        builder.writeInt(%s);\n", indent.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_FLOAT:
            fprintf(out, "%s        builder.writeFloat(%s);\n", indent.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_LONG:
            fprintf(out, "%s        builder.writeLong(%s);\n", indent.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_STRING:
            fprintf(out, "%s        builder.writeString(%s);\n", indent.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_BYTE_ARRAY:
            fprintf(out,
                    "%s        builder.writeByteArray(null == %s ? new byte[0] : "
                    "%s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_BOOLEAN_ARRAY:
            fprintf(out,
                    "%s        builder.writeBooleanArray(null == %s ? new boolean[0] : "
                    "%s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_INT_ARRAY:
        case JAVA_TYPE_ENUM_ARRAY:
            fprintf(out, "%s        builder.writeIntArray(null == %s ? new int[0] : %s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_FLOAT_ARRAY:
            fprintf(out,
                    "%s        builder.writeFloatArray(null == %s ? new float[0] : "
                    "%s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_LONG_ARRAY:
            fprintf(out, "%s        builder.writeLongArray(null == %s ? new long[0] : %s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_STRING_ARRAY:
            fprintf(out,
                    "%s        builder.writeStringArray(null == %s ? new String[0] : "
                    "%s);\n",
                    indent.c_str(), argName.c_str(), argName.c_str());
            break;
        case JAVA_TYPE_ATTRIBUTION_CHAIN: {
            fprintf(out, "%s        builder.writeAttributionChain(\n", indent.c_str());
            fprintf(out, "%s                null == %s ? new int[0] : %s,\n", indent.c_str(),
                    attributionUidName.c_str(), attributionUidName.c_str());
            fprintf(out, "%s                null == %s ? new String[0] : %s);\n", indent.c_str(),
                    attributionTagName.c_str(), attributionTagName.c_str());
            break;
        }
        default:
            // Unsupported types: OBJECT, DOUBLE.
            fprintf(stderr, "Encountered unsupported type (%d) which is %s.", javaType,
                    java_type_name(javaType));
            return 1;
    }
    return 0;
}

static int write_method_body(FILE* out, const vector<java_type_t>& signature,
                             const FieldNumberToAtomDeclSet& fieldNumberToAtomDeclSet,
                             const AtomDecl& attributionDecl, const string& indent) {
    // Start StatsEvent.Builder.
    fprintf(out,
            "%s        final StatsEvent.Builder builder = "
            "StatsEvent.newBuilder();\n",
            indent.c_str());

    // Write atom code.
    fprintf(out, "%s        builder.setAtomId(code);\n", indent.c_str());
    write_annotations(out, ATOM_ID_FIELD_NUMBER, fieldNumberToAtomDeclSet);

    // Write the args.
    int argIndex = 1;
    for (vector<java_type_t>::const_iterator arg = signature.begin(); arg != signature.end();
         arg++) {
        const string argName = "arg" + std::to_string(argIndex);
        const string attributionUidName = attributionDecl.fields.front().name;
        const string attributionTagName = attributionDecl.fields.back().name;
        const int ret = write_java_builder_method_call(out, *arg, argName, attributionUidName,
                                                       attributionTagName, indent);
        if (ret != 0) {
            return ret;
        }
        write_annotations(out, argIndex, fieldNumberToAtomDeclSet);
        argIndex++;
    }
    return 0;
}

static void write_requires_api_annotation(FILE* out, int minApiLevel,
                                          const FieldNumberToAtomDeclSet& fieldNumberToAtomDeclSet,
                                          const vector<java_type_t>& signature) {
    const auto fieldNumberToAtomDeclSetIt = fieldNumberToAtomDeclSet.find(ATOM_ID_FIELD_NUMBER);
    const AtomDeclSet* atomDeclSet = fieldNumberToAtomDeclSetIt == fieldNumberToAtomDeclSet.end()
                                             ? nullptr
                                             : &fieldNumberToAtomDeclSetIt->second;
    const int maxRequiresApiLevel = get_max_requires_api_level(minApiLevel, atomDeclSet, signature);
    if (maxRequiresApiLevel > 0) {
        // Suppress lint error complaining the @RequiresApi annotation is unnecessary because
        // minSdk of the binary is already at least the SDK level specified in @RequiresApi.
        fprintf(out, "    @android.annotation.SuppressLint(\"ObsoleteSdkInt\")\n");
        fprintf(out, "    @RequiresApi(%s)\n",
                get_java_build_version_code(maxRequiresApiLevel).c_str());
    }
}

static int write_java_pushed_methods(FILE* out, const SignatureInfoMap& signatureInfoMap,
                                     const AtomDecl& attributionDecl, const int minApiLevel,
                                     const bool staticMethods) {
    const char* methodPrefix = staticMethods ? "static " : "";
    for (auto signatureInfoMapIt = signatureInfoMap.begin();
         signatureInfoMapIt != signatureInfoMap.end(); signatureInfoMapIt++) {
        const FieldNumberToAtomDeclSet& fieldNumberToAtomDeclSet = signatureInfoMapIt->second;
        const vector<java_type_t>& signature = signatureInfoMapIt->first;
        write_requires_api_annotation(out, minApiLevel, fieldNumberToAtomDeclSet, signature);
        // Print method signature.
        fprintf(out, "    public %svoid write(int code", methodPrefix);
        write_java_method_signature(out, signature, attributionDecl);
        fprintf(out, ") {\n");

        // Print method body.
        string indent("");
        if (minApiLevel == API_Q) {
            fprintf(out, "        if (Build.VERSION.SDK_INT > %s) {\n",
                    get_java_build_version_code(API_Q).c_str());
            indent = "    ";
        }

        const int ret = write_method_body(out, signature, fieldNumberToAtomDeclSet, attributionDecl,
                                          indent);
        if (ret != 0) {
            return ret;
        }
        fprintf(out, "\n");

        fprintf(out, "%s        builder.usePooledBuffer();\n", indent.c_str());
        fprintf(out, "%s        StatsLog.write(builder.build());\n", indent.c_str());

        // Add support for writing using Q schema if this is not the default module.
        if (minApiLevel == API_Q) {
            fprintf(out, "        } else {\n");
            fprintf(out, "            QLogger.write(code");
            int argIndex = 1;
            for (vector<java_type_t>::const_iterator arg = signature.begin();
                 arg != signature.end(); arg++) {
                if (*arg == JAVA_TYPE_ATTRIBUTION_CHAIN) {
                    const char* uidName = attributionDecl.fields.front().name.c_str();
                    const char* tagName = attributionDecl.fields.back().name.c_str();
                    fprintf(out, ", %s, %s", uidName, tagName);
                } else if (is_repeated_field(*arg)) {
                    // Module logging does not support repeated fields.
                    fprintf(stderr, "Module logging does not support repeated fields.\n");
                    return 1;
                } else {
                    fprintf(out, ", arg%d", argIndex);
                }
                argIndex++;
            }
            fprintf(out, ");\n");
            fprintf(out, "        }\n");  // if
        }

        fprintf(out, "    }\n");  // method
        fprintf(out, "\n");
    }
    return 0;
}

static int write_java_pulled_methods(FILE* out, const SignatureInfoMap& signatureInfoMap,
                                     const AtomDecl& attributionDecl, const int minApiLevel,
                                     const bool staticMethods) {
    const char* methodPrefix = staticMethods ? "static " : "";
    for (auto signatureInfoMapIt = signatureInfoMap.begin();
         signatureInfoMapIt != signatureInfoMap.end(); signatureInfoMapIt++) {
        const vector<java_type_t>& signature = signatureInfoMapIt->first;
        const FieldNumberToAtomDeclSet& fieldNumberToAtomDeclSet = signatureInfoMapIt->second;
        write_requires_api_annotation(out, minApiLevel, fieldNumberToAtomDeclSet, signature);
        // Print method signature.
        fprintf(out, "    public %sStatsEvent buildStatsEvent(int code", methodPrefix);
        int ret = write_java_method_signature(out, signature, attributionDecl);
        if (ret != 0) {
            return ret;
        }
        fprintf(out, ") {\n");

        // Print method body.
        const string indent("");
        ret = write_method_body(out, signature, fieldNumberToAtomDeclSet, attributionDecl, indent);
        if (ret != 0) {
            return ret;
        }
        fprintf(out, "\n");

        fprintf(out, "%s        return builder.build();\n", indent.c_str());

        fprintf(out, "    }\n");  // method
        fprintf(out, "\n");
    }
    return 0;
}

static int get_max_requires_api_level(int minApiLevel, const SignatureInfoMap& signatureInfoMap) {
    int maxRequiresApiLevel = 0;
    for (const auto& [signature, fieldNumberToAtomDeclSet] : signatureInfoMap) {
        const auto fieldNumberToAtomDeclSetIt = fieldNumberToAtomDeclSet.find(ATOM_ID_FIELD_NUMBER);
        const AtomDeclSet* atomDeclSet =
                fieldNumberToAtomDeclSetIt == fieldNumberToAtomDeclSet.end()
                        ? nullptr
                        : &fieldNumberToAtomDeclSetIt->second;
        maxRequiresApiLevel =
                std::max(maxRequiresApiLevel,
                         get_max_requires_api_level(minApiLevel, atomDeclSet, signature));
    }
    return maxRequiresApiLevel;
}

static int write_java_class_prelude(FILE* out, const string& javaClass, const bool staticMethods,
                                    const Atoms& atoms, bool hasHistograms,
                                    const vector<string>& excludeList, bool includeExtraSrcs) {
    fprintf(out, "/**\n");
    fprintf(out, " * Utility class for logging statistics events.\n");
    fprintf(out, " */\n");
    fprintf(out, "@android.annotation.Hide\n");

    const char* finalPrefix = staticMethods ? "final " : "";
    fprintf(out, "public %sclass %s {\n", finalPrefix, javaClass.c_str());

    int errors = 0;
    if (hasHistograms) {
        errors += write_java_histogram_helpers(out, atoms.decls, staticMethods);
    }

#ifdef JAVA_INCLUDE_SRCS_DIR
    if (includeExtraSrcs) {
        errors += write_java_srcs_classes(out, JAVA_INCLUDE_SRCS_DIR, excludeList);
    }
#endif
    return errors;
}

/**
 * prints out imports, class definition, helper & utility code
 */
static int write_java_prelude(FILE* out, const string& javaClass, const string& javaPackage,
                              int minApiLevel, const Atoms& atoms, bool staticMethods,
                              bool includeExtraSrcs, bool typeSafe = false) {
    // Print prelude
    fprintf(out, "// This file is autogenerated\n");
    fprintf(out, "\n");
    fprintf(out, "package %s;\n", javaPackage.c_str());
    fprintf(out, "\n");
    fprintf(out, "\n");
    fprintf(out, "import android.os.Build;\n");
    if (minApiLevel <= API_Q) {
        fprintf(out, "import android.os.SystemClock;\n");
    }

    fprintf(out, "import android.util.StatsEvent;\n");
    fprintf(out, "import android.util.StatsLog;\n\n");
    const int maxRequiresApiLevel =
            std::max(get_max_requires_api_level(minApiLevel, atoms.signatureInfoMap),
                     get_max_requires_api_level(minApiLevel, atoms.pulledAtomsSignatureInfoMap));
    if (maxRequiresApiLevel > 0) {
        fprintf(out, "import androidx.annotation.RequiresApi;\n\n");
    }

    if (typeSafe) {
        fprintf(out, "import java.lang.annotation.Retention;\n");
        fprintf(out, "import java.lang.annotation.RetentionPolicy;\n\n");

        fprintf(out, "import android.annotation.IntDef;\n");
        fprintf(out, "import android.annotation.NonNull;\n\n");

        fprintf(out, "import androidx.annotation.VisibleForTesting;\n\n");
    }

    int errors = 0;
    const bool hasHistograms = has_histograms(atoms.decls);
    const vector<string> excludeList =
            hasHistograms ? vector<string>{} : vector<string>{HISTOGRAM_STEM};
#ifdef JAVA_INCLUDE_SRCS_DIR
    if (includeExtraSrcs) {
        errors += write_srcs_header(out, JAVA_INCLUDE_SRCS_DIR, excludeList);
    }
#endif
    if (!includeExtraSrcs && hasHistograms) {
        fprintf(out, "import android.util.statslogapigen.StatsHistogram;\n");
    }

    fprintf(out, "\n");
    fprintf(out, "\n");

    errors += write_java_class_prelude(out, javaClass, staticMethods, atoms, hasHistograms,
                                       excludeList, includeExtraSrcs);

    return errors;
}

static int write_java_epilogue(FILE* out) {
    fprintf(out, "}\n");
    return 0;
}

int write_stats_log_java(FILE* out, const Atoms& atoms, const AtomDecl& attributionDecl,
                         const string& javaClass, const string& javaPackage, const int minApiLevel,
                         const bool supportWorkSource, const bool staticMethods,
                         bool includeExtraSrcs) {
    int errors = write_java_prelude(out, javaClass, javaPackage, minApiLevel, atoms, staticMethods,
                                    includeExtraSrcs);

    write_java_atom_codes(out, atoms, supportWorkSource);
    write_java_enum_values(out, atoms);
    write_java_annotation_constants(out, minApiLevel);

    // Print write methods.
    fprintf(out, "    // Write methods\n");
    errors += write_java_pushed_methods(out, atoms.signatureInfoMap, attributionDecl, minApiLevel,
                                        staticMethods);
    errors += write_java_non_chained_methods(out, atoms.nonChainedSignatureInfoMap, staticMethods);
    errors += write_java_pulled_methods(out, atoms.pulledAtomsSignatureInfoMap, attributionDecl,
                                        minApiLevel, staticMethods);
    if (supportWorkSource) {
        errors += write_java_work_source_methods(out, atoms.signatureInfoMap);
    }

    if (minApiLevel == API_Q) {
        errors += write_java_q_logger_class(out, atoms.signatureInfoMap, attributionDecl);
    }

    errors += write_java_epilogue(out);

    return errors;
}

static int write_java_enums_typesafe(FILE* out, const AtomDecl& atomDecl) {
    map<string, AtomField> enums;
    if (get_enum_types(atomDecl, enums) != 0) {
        return 1;
    }

    for (const auto& [_, field] : enums) {
        fprintf(out, "        @Retention(RetentionPolicy.SOURCE)\n");
        fprintf(out, "        @IntDef({\n");
        size_t i = 0;
        for (const auto& [_, name] : field.enumValues) {
            fprintf(out, "            %s", make_constant_name(name).c_str());
            const char* comma = (i == field.enumValues.size() - 1) ? "" : ",";
            fprintf(out, "%s\n", comma);
            i++;
        }
        fprintf(out, "        })\n");
        fprintf(out, "        public @interface %s {}\n", field.enumTypeName.c_str());

        for (const auto& [val, name] : field.enumValues) {
            fprintf(out, "        public static final int %s = %d;\n",
                    make_constant_name(name).c_str(), val);
        }
        fprintf(out, "\n");
    }
    return 0;
}

static int write_java_atom_types(FILE* out, const Atoms& atoms, bool staticMethods) {
    const char* finalPrefix = staticMethods ? "final " : "";

    for (const auto& atomDecl : atoms.decls) {
        if (atomDecl->atomType == ATOM_TYPE_PUSHED) {
            fprintf(out, "    // Usage: new %s().setXYZ().write();\n", atomDecl->message.c_str());
        } else {
            fprintf(out, "    // Usage: statsEventList.add(%s().setXYZ().build());\n",
                    atomDecl->message.c_str());
        }

        fprintf(out, "    public static %sclass %s {\n", finalPrefix, atomDecl->message.c_str());

        // write enum definitions
        if (write_java_enums_typesafe(out, *atomDecl) != 0) {
            return 1;
        }

        // write setters
        for (const auto& field : atomDecl->fields) {
            if (field.javaType == JAVA_TYPE_ATTRIBUTION_CHAIN) {
                fprintf(out,
                        "        @NonNull\n"
                        "        public %s setAttributionChain(int[] uid, "
                        "java.lang.String[] tag) {\n",
                        atomDecl->message.c_str());
                fprintf(out, "            this.m%sUids = uid;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            this.m%sTags = tag;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            return this;\n");
                fprintf(out, "        }\n\n");

                fprintf(out,
                        "        @NonNull\n"
                        "        public %s setAttributionNode(int uid, "
                        "java.lang.String tag) {\n",
                        atomDecl->message.c_str());
                fprintf(out, "            this.m%sUids = new int[] { uid };\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            this.m%sTags = new java.lang.String[] { tag };\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            return this;\n");
                fprintf(out, "        }\n\n");

                // TODO (b/313088483): Add setAttributionChain(WorkSource) when WorkSource support
                // is added.

            } else {
                fprintf(out, "        public %s set%s(", atomDecl->message.c_str(),
                        snake_to_pascal(field.name).c_str());
                if (field.javaType == JAVA_TYPE_ENUM) {
                    fprintf(out, "@%s ", field.enumTypeName.c_str());
                }
                fprintf(out, "%s value) {\n", java_type_name(field.javaType));
                fprintf(out, "            this.m%s = value;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            return this;\n");
                fprintf(out, "        }\n\n");
            }
        }

        // write getters with package-private visibility and @VisibleForTesting annotation since
        // these are primarily intended for testing.
        for (const auto& field : atomDecl->fields) {
            fprintf(out, "        @VisibleForTesting\n");
            if (field.javaType == JAVA_TYPE_ATTRIBUTION_CHAIN) {
                fprintf(out, "        int[] getAttributionChainUids() {\n");
                fprintf(out, "            return this.m%sUids;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "        }\n\n");

                fprintf(out, "        java.lang.String[] getAttributionChainTags() {\n");
                fprintf(out, "            return this.m%sTags;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "        }\n\n");
            } else {
                if (field.javaType == JAVA_TYPE_ENUM) {
                    fprintf(out, "        @%s\n", field.enumTypeName.c_str());
                }
                fprintf(out, "        %s get%s() {\n", java_type_name(field.javaType),
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "            return this.m%s;\n", snake_to_pascal(field.name).c_str());
                fprintf(out, "        }\n\n");
            }
        }

        // stats event method signature
        if (atomDecl->atomType == ATOM_TYPE_PUSHED) {
            fprintf(out, "        public void write() {\n");
        } else {
            fprintf(out, "        public StatsEvent build() {\n");
        }

        fprintf(out, "            final StatsEvent.Builder builder = StatsEvent.newBuilder();\n");
        fprintf(out, "            builder.setAtomId(sAtomId);\n");
        const auto atomAnnotations = atomDecl->fieldNumberToAnnotations.find(ATOM_ID_FIELD_NUMBER);
        if (atomAnnotations != atomDecl->fieldNumberToAnnotations.end()) {
            write_annotation_set(out, atomAnnotations->second, "", "builder.", "");
        }

        for (const auto& field : atomDecl->fields) {
            const string argName = "this.m" + snake_to_pascal(field.name);
            const string attributionUidName = "this.m" + snake_to_pascal(field.name) + "Uids";
            const string attributionTagName = "this.m" + snake_to_pascal(field.name) + "Tags";

            const int ret = write_java_builder_method_call(
                    out, field.javaType, argName, attributionUidName, attributionTagName, "    ");
            if (ret != 0) {
                return ret;
            }

            auto annotations = atomDecl->fieldNumberToAnnotations.find(field.fieldNumber);
            if (annotations != atomDecl->fieldNumberToAnnotations.end()) {
                const string fieldArgName = "this.m" + snake_to_pascal(field.name);
                write_annotation_set(out, annotations->second, fieldArgName, "builder.", "");
            }
        }

        fprintf(out, "\n");

        // stats event method footer
        if (atomDecl->atomType == ATOM_TYPE_PUSHED) {
            fprintf(out, "            builder.usePooledBuffer();\n");
            fprintf(out, "            StatsLog.write(builder.build());\n");
        } else {
            fprintf(out, "            return builder.build();\n");
        }
        fprintf(out, "        }\n\n");

        // generate fields
        for (const auto& field : atomDecl->fields) {
            if (field.javaType == JAVA_TYPE_ATTRIBUTION_CHAIN) {
                fprintf(out, "        private int[] m%sUids;\n",
                        snake_to_pascal(field.name).c_str());
                fprintf(out, "        private java.lang.String[] m%sTags;\n",
                        snake_to_pascal(field.name).c_str());
            } else {
                // printing field type & its name
                fprintf(out, "        private %s m%s", java_type_name(field.javaType),
                        snake_to_pascal(field.name).c_str());

                // printing field default value if provided & supported
                if (write_field_default_value(out, field, true /* isJava */) != 0) {
                    return 1;
                }
                fprintf(out, ";\n");
            }
        }

        fprintf(out, "\n");
        fprintf(out, "        public static final int sAtomId = %d;\n",
                static_cast<int>(atomDecl->code));

        fprintf(out, "    };\n\n");
    }
    return 0;
}

int write_stats_log_java_typesafe(FILE* out, const Atoms& atoms,
                                  const AtomDecl& /*attributionDecl*/, const string& javaClass,
                                  const string& javaPackage, const int minApiLevel,
                                  const bool supportWorkSource, const bool staticMethods,
                                  bool includeExtraSrcs) {
    if (supportWorkSource) {
        fprintf(stderr, "Type safe codegen does not support work source (b/501603630).\n");
        return 1;
    }

    int errors = write_java_prelude(out, javaClass, javaPackage, minApiLevel, atoms, staticMethods,
                                    includeExtraSrcs, /*typeSafe=*/true);
    write_java_annotation_constants(out, minApiLevel);
    errors += write_java_atom_types(out, atoms, staticMethods);
    errors += write_java_epilogue(out);
    return errors;
}

}  // namespace stats_log_api_gen
}  // namespace android
