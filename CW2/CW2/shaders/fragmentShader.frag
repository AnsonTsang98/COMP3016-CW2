#version 460
//Colour value to send to next stage
out vec4 FragColor;

//Texture coordinates from last stage
in vec2 textureFrag;

uniform sampler2D texture_diffuse1;

void main()
{
    vec4 color = texture(texture_diffuse1, textureFrag);
    if (color.a < 0.04) discard;
    //Setting of colour coordinates to colour map
    FragColor = color;
}