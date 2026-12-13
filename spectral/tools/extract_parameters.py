#!/usr/bin/env python3
"""
Vital Parameter Extractor
Extracts all parameter definitions from synth_parameters.cpp and outputs JSON.
"""
import re
import json
import sys

def extract_parameters():
    """Parse synth_parameters.cpp and extract all parameter definitions."""
    with open(r'C:\Users\User\Documents\aplicacion rea\vital-upstream\src\common\synth_parameters.cpp', 'r', encoding='utf-8') as f:
        content = f.read()

    # Also read synth_strings.h for string lookups
    with open(r'C:\Users\User\Documents\aplicacion rea\vital-upstream\src\interface\look_and_feel\synth_strings.h', 'r', encoding='utf-8') as f:
        strings_content = f.read()

    # More flexible pattern to match individual ValueDetails entries
    # Handles expressions like kNumFilterModels - 1.0, SynthLfo::kNumSyncTypes - 1, etc.
    # Also handles string_lookup being either nullptr, &something, or strings::Something
    entry_pattern = re.compile(
        r'\{\s*"([^"]+)"\s*,\s*'          # name
        r'(0x[0-9a-fA-F]+|\d+)\s*,\s*'    # version_added (hex or decimal)
        r'([^,]+?)\s*,\s*'                # min (can be expression)
        r'([^,]+?)\s*,\s*'                # max (can be expression)
        r'([^,]+?)\s*,\s*'                # default_value (can be expression)
        r'([^,]+?)\s*,\s*'                # post_offset (can be expression)
        r'([^,]+?)\s*,\s*'                # display_multiply (can be expression)
        r'ValueDetails::(\w+)\s*,\s*'     # value_scale
        r'(true|false)\s*,\s*'            # display_invert
        r'"([^"]*)"\s*,\s*'               # display_units
        r'"([^"]*)"\s*,\s*'               # display_name
        r'(?:nullptr|&[^}]+|[a-zA-Z_][a-zA-Z0-9_:]*\s*)'  # string_lookup (various forms)
        r'\s*\}',                         # closing brace
        re.DOTALL
    )

    def parse_value(val_str):
        """Parse a value string that might be a float, int, or expression."""
        val_str = val_str.strip().rstrip('f')
        # Try to evaluate simple expressions
        try:
            # Handle simple arithmetic expressions
            if any(op in val_str for op in [' - ', ' + ', '*', '/']):
                # Replace known constants
                val_str = val_str.replace('kNumFilterModels', '10')
                val_str = val_str.replace('kNumOscillatorWaveFrames', '257')
                val_str = val_str.replace('SynthOscillator::kNumUnisonStackTypes', '11')
                val_str = val_str.replace('SynthOscillator::kNumDistortionTypes', '10')
                val_str = val_str.replace('SynthOscillator::kNumSpectralMorphTypes', '10')
                val_str = val_str.replace('SynthLfo::kNumSyncTypes', '7')
                val_str = val_str.replace('SynthLfo::kNumSyncOptions', '4')
                val_str = val_str.replace('RandomLfo::kNumStyles', '4')
                val_str = val_str.replace('constants::kNumSourceDestinations', '30')
                val_str = val_str.replace('constants::kNumEffects', '9')
                val_str = val_str.replace('PredefinedWaveFrames::kNumShapes', '6')
                val_str = val_str.replace('VoiceHandler::kNumVoicePriorities', '5')
                val_str = val_str.replace('VoiceHandler::kNumVoiceOverrides', '5')
                val_str = val_str.replace('vital::MultibandCompressor::kNumBandOptions', '4')
                val_str = val_str.replace('DigitalSvf::kMinGain', '-24.0')
                val_str = val_str.replace('DigitalSvf::kMaxGain', '24.0')
                val_str = val_str.replace('Distortion::kMinDrive', '-30.0')
                val_str = val_str.replace('Distortion::kMaxDrive', '30.0')
                val_str = val_str.replace('kMaxPolyphony', '33')
                val_str = val_str.replace('kDegreesPerCycle', '360.0')
                val_str = val_str.replace('vital::utils::factorial(vital::kNumEffects)', '362880')
                # Evaluate
                return float(eval(val_str))
            return float(val_str)
        except:
            # If we can't parse, return a default
            print(f"Warning: Could not parse value: {val_str}")
            return 0.0

    def parse_all_entries(text):
        """Parse all ValueDetails entries in the given text."""
        params = []
        for match in entry_pattern.finditer(text):
            params.append({
                'name': match.group(1),
                'version_added': int(match.group(2), 0),
                'min': parse_value(match.group(3)),
                'max': parse_value(match.group(4)),
                'default': parse_value(match.group(5)),
                'post_offset': parse_value(match.group(6)),
                'display_multiply': parse_value(match.group(7)),
                'value_scale': match.group(8),
                'display_invert': match.group(9) == 'true',
                'display_units': match.group(10),
                'display_name': match.group(11),
            })
        return params

    # Find all parameter list arrays and parse them
    arrays = {
        'parameter_list': 'base',
        'env_parameter_list': 'env',
        'lfo_parameter_list': 'lfo',
        'random_lfo_parameter_list': 'random_lfo',
        'filter_parameter_list': 'filter',
        'osc_parameter_list': 'osc',
        'mod_parameter_list': 'mod',
    }

    all_params = {}
    for array_name, key in arrays.items():
        pattern = rf'const ValueDetails ValueDetailsLookup::{array_name}\[\]\s*=\s*\{{(.*?)\n\s*\}};'
        match = re.search(pattern, content, re.DOTALL)
        if match:
            all_params[key] = parse_all_entries(match.group(1))
            print(f"Found {array_name}: {len(all_params[key])} parameters")
        else:
            print(f"NOT FOUND: {array_name}")
            all_params[key] = []

    # Find string lookups in synth_strings.h
    string_lookup_pattern = re.compile(r'const std::string\s+(\w+)\[\]\s*=\s*\{(.*?)\n\s*\};', re.DOTALL)
    string_lookups = {}
    for match in string_lookup_pattern.finditer(strings_content):
        name = match.group(1)
        items = [item.strip().strip('"') for item in match.group(2).split(',') if item.strip()]
        if items and len(items) > 1:
            string_lookups[name] = items

    print(f"Found string lookups: {list(string_lookups.keys())}")

    # Find constants like kEnvIdPrefix, kEnvNamePrefix etc. in synth_parameters.cpp
    const_pattern = re.compile(r'const std::string\s+(\w+)\s*=\s*"([^"]+)"')
    constants = {}
    for match in const_pattern.finditer(content):
        constants[match.group(1)] = match.group(2)

    # Now expand the parameters with group prefixes
    expanded_params = list(all_params.get('base', []))

    # Number of each module type (from synth_constants.h)
    num_oscillators = 3
    num_lfos = 8
    num_envelopes = 6
    num_filters = 2
    num_random_lfos = 4
    max_modulations = 64

    # Expand env parameters
    for i in range(num_envelopes):
        for p in all_params.get('env', []):
            expanded_params.append({
                **p,
                'name': f'env_{i+1}_{p["name"]}',
                'display_name': f'Envelope {i+1} {p["display_name"]}'
            })

    # Expand lfo parameters
    for i in range(num_lfos):
        for p in all_params.get('lfo', []):
            expanded_params.append({
                **p,
                'name': f'lfo_{i+1}_{p["name"]}',
                'display_name': f'LFO {i+1} {p["display_name"]}'
            })

    # Expand random_lfo parameters
    for i in range(num_random_lfos):
        for p in all_params.get('random_lfo', []):
            expanded_params.append({
                **p,
                'name': f'random_{i+1}_{p["name"]}',
                'display_name': f'Random {i+1} {p["display_name"]}'
            })

    # Expand filter parameters (filter_1 and filter_2)
    for i in range(num_filters):
        for p in all_params.get('filter', []):
            expanded_params.append({
                **p,
                'name': f'filter_{i+1}_{p["name"]}',
                'display_name': f'Filter {i+1} {p["display_name"]}'
            })

    # Expand fx filter parameters (filter_fx_ prefix)
    for p in all_params.get('filter', []):
        expanded_params.append({
            **p,
            'name': f'filter_fx_{p["name"]}',
            'display_name': f'FX Filter {p["display_name"]}'
        })

    # Expand osc parameters (osc_1, osc_2, osc_3)
    for i in range(num_oscillators):
        for p in all_params.get('osc', []):
            expanded_params.append({
                **p,
                'name': f'osc_{i+1}_{p["name"]}',
                'display_name': f'Oscillator {i+1} {p["display_name"]}'
            })

    # Expand modulation parameters
    for i in range(max_modulations):
        for p in all_params.get('mod', []):
            expanded_params.append({
                **p,
                'name': f'modulation_{i+1}_{p["name"]}',
                'display_name': f'Modulation {i+1} {p["display_name"]}'
            })

    # Map string lookups to parameters
    lookup_mapping = {
        'kOffOnNames': ['on', 'switch', 'bypass', 'off_on', 'enabled'],
        'kFilterModelNames': ['model'],
        'kFilterStyleNames': ['style'],
        'kDelayStyleNames': ['delay_style'],
        'kFrequencySyncNames': ['sync'],
        'kSyncedFrequencyNames': ['tempo'],
        'kDistortionTypeNames': ['distortion_type'],
        'kDistortionFilterOrderNames': ['distortion_filter_order'],
        'kCompressorBandNames': ['compressor_enabled_bands'],
        'kUnisonStackNames': ['stack_style'],
        'kPhaseDistortionNames': ['distortion_type'],
        'kSpectralMorphNames': ['spectral_morph_type'],
        'kDestinationNames': ['destination'],
        'kOversamplingNames': ['oversampling'],
        'kStereoModeNames': ['stereo_mode'],
        'kSmoothModeNames': ['smooth_mode'],
        'kSyncNames': ['sync_type'],
        'kRandomNames': ['style'],
        'kVoicePriorityNames': ['voice_priority'],
        'kVoiceOverrideNames': ['voice_override'],
        'kWavetableDimensionNames': [],
        'kDiodeStyleNames': [],
        'kCombStyleNames': [],
        'kPaintPatternNames': [],
        'kEqLowModeNames': ['eq_low_mode'],
        'kEqBandModeNames': ['eq_band_mode'],
        'kEqHighModeNames': ['eq_high_mode'],
        'kPredefinedWaveformNames': ['sub_waveform'],
    }

    # Apply string lookups to expanded parameters
    for param in expanded_params:
        base_name = param['name'].split('_')[-1]  # Last part after prefix
        for lookup_key, param_names in lookup_mapping.items():
            if base_name in param_names or any(pn in param['name'] for pn in param_names):
                if lookup_key in string_lookups:
                    param['string_lookup'] = string_lookups[lookup_key]
                    break

    return {
        'base_parameters': all_params.get('base', []),
        'groups': {k: v for k, v in all_params.items() if k != 'base'},
        'expanded_parameters': expanded_params,
        'string_lookups': string_lookups,
        'constants': constants,
        'module_counts': {
            'oscillators': num_oscillators,
            'lfo': num_lfos,
            'envelopes': num_envelopes,
            'filters': num_filters,
            'random_lfos': num_random_lfos,
            'macros': 4,
            'max_modulations': max_modulations
        }
    }

if __name__ == '__main__':
    data = extract_parameters()
    if data:
        with open(r'C:\Users\User\Documents\aplicacion rea\spectral\params\vital_parameters.json', 'w', encoding='utf-8') as f:
            json.dump(data, f, indent=2)
        print(f"Extracted {len(data['base_parameters'])} base parameters")
        print(f"Expanded to {len(data['expanded_parameters'])} total parameters")
        print(f"String lookups: {list(data['string_lookups'].keys())}")
    else:
        print("Failed to extract parameters")
        sys.exit(1)