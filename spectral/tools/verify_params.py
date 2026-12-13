import json
with open(r'C:\Users\User\Documents\aplicacion rea\spectral\params\vital_parameters.json', 'r') as f:
    data = json.load(f)

print('Base params:', len(data['base_parameters']))
print('Expanded params:', len(data['expanded_parameters']))
print()
print('Sample base params:')
for p in data['base_parameters'][:5]:
    print(f"  {p['name']}: min={p['min']}, max={p['max']}, default={p['default']}, scale={p['value_scale']}")

print()
print('Sample expanded params:')
for p in data['expanded_parameters'][:10]:
    sl = ' [lookup]' if 'string_lookup' in p else ''
    print(f"  {p['name']}: {p['display_name']}{sl}")

print()
print('String lookup example (kFilterModelNames):', data['string_lookups'].get('kFilterModelNames', 'NOT FOUND')[:5])
print('String lookup example (kOffOnNames):', data['string_lookups'].get('kOffOnNames', 'NOT FOUND'))