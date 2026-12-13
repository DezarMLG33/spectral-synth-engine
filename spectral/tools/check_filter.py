import re
with open(r'C:\Users\User\Documents\aplicacion rea\vital-upstream\src\common\synth_parameters.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Find filter_parameter_list
match = re.search(r'filter_parameter_list\[\]\s*=\s*\{(.*?)\n\s*\};', content, re.DOTALL)
if match:
    text = match.group(1)
    # Count entries
    entries = re.findall(r'\{\s*\"', text)
    print(f'Filter params found: {len(entries)}')
    # Show first 3000 chars
    print(text[:3000])