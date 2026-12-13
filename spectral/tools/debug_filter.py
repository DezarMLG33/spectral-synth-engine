import re
with open(r'C:\Users\User\Documents\aplicacion rea\vital-upstream\src\common\synth_parameters.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Find filter_parameter_list
match = re.search(r'filter_parameter_list\[\]\s*=\s*\{(.*?)\n\s*\};', content, re.DOTALL)
if match:
    text = match.group(1)
    
    # Try the entry pattern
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
        r'(?:nullptr|&[^}]+)'             # string_lookup
        r'\s*\}',                         # closing brace
        re.DOTALL
    )

    matches = list(entry_pattern.finditer(text))
    print(f"Regex matches: {len(matches)}")
    for m in matches:
        print(f"  {m.group(1)}")
    
    # Show the raw text
    print("\n--- Raw text ---")
    print(text)