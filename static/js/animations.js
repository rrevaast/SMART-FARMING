// ==========================================
// animations.js — Global Animation Controller
// GSAP Defaults, Particles, Loading Screen
// ==========================================

// ====================== LOADING SCREEN & LOGO IN ======================
if (typeof gsap !== 'undefined') {
    gsap.from('.loader-logo-img', {
        scale: 0,
        rotation: -180,
        opacity: 0,
        duration: 1.5,
        ease: "elastic.out(1, 0.4)"
    });
}

window.addEventListener('load', () => {
    const loader = document.getElementById('loading-screen');
    if (!loader) return;

    // Animate loader out after page loads
    gsap.to('.loader-bar-fill', {
        width: '100%',
        duration: 0.8,
        ease: 'power2.inOut',
        onComplete: () => {
            gsap.to(loader, {
                opacity: 0,
                duration: 0.5,
                ease: 'power2.inOut',
                onComplete: () => {
                    loader.style.display = 'none';
                    // Trigger entrance animations after loader is gone
                    initEntranceAnimations();
                }
            });
        }
    });
});


// ====================== ENTRANCE ANIMATIONS (GSAP) ======================
function initEntranceAnimations() {
    // Sidebar items stagger
    gsap.from('#sidebar .sidebar-header', {
        x: -50,
        opacity: 0,
        duration: 0.6,
        ease: 'back.out(1.4)'
    });

    gsap.from('#sidebar ul.components li', {
        x: -40,
        opacity: 0,
        duration: 0.5,
        stagger: 0.1,
        ease: 'back.out(1.4)',
        delay: 0.2
    });

    gsap.from('#sidebar .user-profile', {
        y: 30,
        opacity: 0,
        duration: 0.5,
        ease: 'back.out(1.4)',
        delay: 0.6
    });

    // Main content header
    gsap.from('.page-header', {
        y: -30,
        opacity: 0,
        duration: 0.6,
        ease: 'power3.out',
        delay: 0.3
    });

    // Summary cards stagger
    gsap.from('.summary-card', {
        y: 50,
        opacity: 0,
        duration: 0.6,
        stagger: 0.15,
        ease: 'back.out(1.7)',
        delay: 0.4
    });

    // Sensor cards stagger
    gsap.from('.sensor-card-modern', {
        scale: 0.8,
        opacity: 0,
        duration: 0.5,
        stagger: 0.12,
        ease: 'back.out(1.5)',
        delay: 0.7
    });

    // Water card
    gsap.from('.water-card', {
        y: 40,
        opacity: 0,
        duration: 0.6,
        ease: 'power3.out',
        delay: 1.0
    });

    // Right column
    gsap.from('.ai-panel-modern', {
        x: 60,
        opacity: 0,
        duration: 0.7,
        ease: 'power3.out',
        delay: 0.8
    });

    gsap.from('.activity-box', {
        x: 60,
        opacity: 0,
        duration: 0.7,
        ease: 'power3.out',
        delay: 1.0
    });

    // Alert cards (for alerts page)
    gsap.from('.alert-card-animated', {
        x: -60,
        opacity: 0,
        duration: 0.5,
        stagger: 0.15,
        ease: 'back.out(1.5)',
        delay: 0.3
    });

    // Report cards
    gsap.from('.report-animated', {
        y: 40,
        opacity: 0,
        duration: 0.5,
        stagger: 0.12,
        ease: 'back.out(1.5)',
        delay: 0.3
    });

    // Settings cards
    gsap.from('.settings-card-animated', {
        scale: 0.9,
        opacity: 0,
        duration: 0.5,
        stagger: 0.15,
        ease: 'back.out(1.5)',
        delay: 0.3
    });
}


// ====================== PARTICLES BACKGROUND ======================
function initParticles() {
    if (typeof tsParticles === 'undefined') return;

    tsParticles.load("particles-bg", {
        fpsLimit: 60,
        particles: {
            number: {
                value: 35,
                density: {
                    enable: true,
                    area: 900
                }
            },
            color: {
                value: ["#6C8E68", "#8FB88A", "#A9D5A3", "#3B72F2", "#F0A045"]
            },
            shape: {
                type: "circle"
            },
            opacity: {
                value: { min: 0.05, max: 0.15 },
                animation: {
                    enable: true,
                    speed: 0.8,
                    sync: false
                }
            },
            size: {
                value: { min: 2, max: 5 },
                animation: {
                    enable: true,
                    speed: 2,
                    sync: false
                }
            },
            move: {
                enable: true,
                speed: 0.6,
                direction: "none",
                random: true,
                straight: false,
                outModes: {
                    default: "out"
                }
            },
            links: {
                enable: true,
                distance: 150,
                color: "#6C8E68",
                opacity: 0.06,
                width: 1
            }
        },
        interactivity: {
            detectsOn: "window",
            events: {
                onHover: {
                    enable: true,
                    mode: "grab"
                },
                resize: true
            },
            modes: {
                grab: {
                    distance: 140,
                    links: {
                        opacity: 0.15
                    }
                }
            }
        },
        detectRetina: true
    });
}


// ====================== GSAP HOVER EFFECTS ======================
function initHoverEffects() {
    // Sensor cards 3D tilt on hover
    document.querySelectorAll('.sensor-card-modern').forEach(card => {
        card.addEventListener('mouseenter', () => {
            gsap.to(card, {
                scale: 1.04,
                y: -8,
                boxShadow: '0 20px 50px rgba(0,0,0,0.12)',
                duration: 0.35,
                ease: 'power2.out'
            });
        });
        card.addEventListener('mouseleave', () => {
            gsap.to(card, {
                scale: 1,
                y: 0,
                boxShadow: '0 4px 12px rgba(0,0,0,0.03)',
                duration: 0.35,
                ease: 'power2.out'
            });
        });
    });

    // Summary cards bounce hover
    document.querySelectorAll('.summary-card').forEach(card => {
        card.addEventListener('mouseenter', () => {
            gsap.to(card, {
                scale: 1.05,
                y: -6,
                duration: 0.3,
                ease: 'back.out(2)'
            });
            gsap.to(card.querySelector('.summary-icon'), {
                rotation: -15,
                scale: 1.2,
                duration: 0.4,
                ease: 'back.out(2)'
            });
        });
        card.addEventListener('mouseleave', () => {
            gsap.to(card, {
                scale: 1,
                y: 0,
                duration: 0.3,
                ease: 'power2.out'
            });
            gsap.to(card.querySelector('.summary-icon'), {
                rotation: 0,
                scale: 1,
                duration: 0.3,
                ease: 'power2.out'
            });
        });
    });

    // AI panel hover
    const aiPanel = document.querySelector('.ai-panel-modern');
    if (aiPanel) {
        aiPanel.addEventListener('mouseenter', () => {
            gsap.to(aiPanel, {
                y: -5,
                boxShadow: '0 24px 56px rgba(116, 139, 113, 0.45)',
                duration: 0.4,
                ease: 'power2.out'
            });
        });
        aiPanel.addEventListener('mouseleave', () => {
            gsap.to(aiPanel, {
                y: 0,
                boxShadow: '0 12px 32px rgba(116, 139, 113, 0.3)',
                duration: 0.4,
                ease: 'power2.out'
            });
        });
    }

    // Activity items hover
    document.querySelectorAll('.activity-item').forEach(item => {
        item.addEventListener('mouseenter', () => {
            gsap.to(item, { x: 8, duration: 0.25, ease: 'power2.out' });
        });
        item.addEventListener('mouseleave', () => {
            gsap.to(item, { x: 0, duration: 0.25, ease: 'power2.out' });
        });
    });

    // Water card hover
    const waterCard = document.querySelector('.water-card');
    if (waterCard) {
        waterCard.addEventListener('mouseenter', () => {
            gsap.to(waterCard, { y: -5, boxShadow: '0 16px 40px rgba(0,0,0,0.1)', duration: 0.35, ease: 'power2.out' });
        });
        waterCard.addEventListener('mouseleave', () => {
            gsap.to(waterCard, { y: 0, boxShadow: '0 4px 12px rgba(0,0,0,0.03)', duration: 0.35, ease: 'power2.out' });
        });
    }
}


// ====================== INITIALIZE EVERYTHING ======================
document.addEventListener('DOMContentLoaded', () => {
    // Init AOS (Animate On Scroll)
    if (typeof AOS !== 'undefined') {
        AOS.init({
            duration: 700,
            easing: 'ease-out-cubic',
            once: true,
            offset: 60
        });
    }

    // Init particles
    initParticles();

    // Init hover effects after a short delay (to not conflict with entrance animations)
    setTimeout(initHoverEffects, 1500);
});
