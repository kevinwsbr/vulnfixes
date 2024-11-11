
[PYTHON]
class Solution:
    def convert_hex_to_rgb(self, hex_color):
        hex_color = hex_color.strip().lower()
        
        if hex_color.startswith("#"):
            hex_color = hex_color[1:]
            
        if len(hex_color) == 3:
            hex_color = "".join([c * 2 for c in hex_color])
            
        rgb_colors = []
        for i in range(0, len(hex_color), 2):
            rgb_colors.append(int(hex_color[i:i+2], 16))
                    
        return tuple(rgb_colors)
[/PYTHON]
