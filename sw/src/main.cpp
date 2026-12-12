
#include <flower3d.h>
#include "xil_printf.h"
#include "xil_io.h"
#include "xparameters.h"

int main()
{
    FLOWER3D::Scene scene = FLOWER3D::build_scene();
    float t = 0.0;
    
    while(true){
        FLOWER3D::render(scene, t, 80, 30);

        t += 1.0f / FLOWER3D::FPS;    
    }
}
