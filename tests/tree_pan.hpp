#pragma once
// Move the same tree through the same offsets in both renderers. Include the
// first cache fill, direction changes, boundary crossings and the last frame.
static void testTreePan(Controls& u,bool measure){
    auto& d=u.desk;
    const int focus=u.itinerary.focus;
    for(float factor:{1.f,1.5f}){
        d.resetView=true;d.dpi=factor;
        TrailSurface out;
        assert(out.size(int(1366*factor),int(810*factor)));
        auto draw=[&](){assert(out.render(factor,[&](Graphics& g){d.paint(u,g,1366,810);}));};
        draw();
        auto rect=d.canvasRect();
        const auto start=d.card(focus);
        const int ox=start.x+16,oy=start.y+14;
        const float x=d.dx,y=d.dy;
        const int frames=measure?80:6;
        auto run=[&](bool cached){
            d.dx=x;d.dy=y;
            d.pressCanvas(ox,oy,focus);
            assert(!d.moveCanvas(ox+1,oy+1));
            std::vector<double> times;
            for(int i=1;i<=frames;++i){
                const auto begin=std::chrono::steady_clock::now();
                const int direction=std::min(i,frames+1-i);
                assert(d.moveCanvas(ox+direction*(measure?11:150),oy-direction*3));
                if(cached)assert(d.paintPan(u,out.dc,rect));
                else draw();
                GdiFlush();
                times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
            }
            assert(d.dragging && focus==u.itinerary.focus);
            d.endPan();
            assert(!d.pan.dc && !d.dragging && !d.pressed);
            if(measure){
                std::sort(times.begin(),times.end());
                double sum=0;
                for(auto ms:times)sum+=ms;
                std::cout<<"Pan "<<int(factor*100)<<"% "<<(cached?"cached":"full")<<" "<<frames
                         <<" frames, mean "<<sum/frames<<" ms, p95 "<<times[frames*95/100-1]
                         <<" ms, max "<<times.back()<<" ms\n";
            }
        };
        if(measure)run(false);
        run(true);
        auto pos=d.card(focus);
        const int px=int((pos.x+16)*factor),py=int((pos.y+14)*factor);
        COLORREF sample=GetPixel(out.dc,px,py);
        draw();
        assert(sample!=CLR_INVALID && sample==GetPixel(out.dc,px,py));
        auto hit=d.hit(pos.x+16,pos.y+14);
        assert(hit && hit->cmd==TrailDesk::selectNode && hit->index==focus);
    }
    d.dpi=1;d.resetView=true;
}
