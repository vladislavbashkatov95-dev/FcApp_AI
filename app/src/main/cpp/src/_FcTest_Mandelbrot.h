#ifndef _FCTEST_MANDELBROT_H
#define _FCTEST_MANDELBROT_H


typedef struct _FcTest_Mandelbrot_t {
	FcPlatform_t*		mPlatform;
	FcUI_t				mUI;
	FcGL_Program_t mProgram;
	FcGL_Buffer_v1_t mBuffer;
	GLint mProgram_Zoom_ID;
	GLint mProgram_ResolutionID;
	GLint mProgram_CenterID;
	GLint mProgram_maxIter_ID;
	GLfloat mZoom;
	GLfloat mOffset[2];
	GLfloat mWindow_WidthHeight[2];
	GLfloat mPrevX, mPrevY;
	GLfloat mPinchDist;
	GLfloat mPinchFinger0X, mPinchFinger0Y;
	GLfloat mPinchFinger1X, mPinchFinger1Y;
	bool mIsMouseDown;
	bool mHasTwoFingers;
	bool mQuit;
} _FcTest_Mandelbrot_t;

const char* pVertexMandelbrot = GLSL(
precision highp float;
precision highp int;

in vec2 positions;

void main() {
	gl_Position = vec4(positions, 0.0, 1.0);
}
);


const char* pFragmentMandelbrot = GLSL(
		precision highp float;
		precision highp int;

out vec4 FragColor;

uniform vec2 u_resolution; // Размер окна (ширина, высота)
uniform vec2 u_center;     // Координаты центра камеры (по умолчанию: vec2(-0.5, 0.0))
uniform float u_zoom;      // Масштаб (по умолчанию: 1.0)
uniform int u_maxIter;     // Максимум итераций (например: 100 или 256)

void main() {
	// Нормализация координат экрана в диапазон [-1, 1] с учетом пропорций (aspect ratio)
	vec2 uv = (gl_FragCoord.xy - 0.5 * u_resolution.xy) / u_resolution.y;

	// Вычисление комплексной константы c с учетом зума и сдвига камеры
	vec2 c = u_center + uv * (2.5 / u_zoom);
	vec2 z = vec2(0.0);

	int iter = 0;
	for (int i = 0; i < u_maxIter; i++) {
		// Формула Мандельброта: z = z^2 + c
		// (x + yi)^2 = (x^2 - y^2) + (2xy)i
		float x = (z.x * z.x - z.y * z.y) + c.x;
		float y = (2.0 * z.x * z.y) + c.y;

		z = vec2(x, y);

		// Если модуль числа > 2 (квадрат модуля > 4), точка уходит в бесконечность
		if (dot(z, z) > 4.0) {
			break;
		}
		iter++;
	}

	// Окрашивание пикселя
	if (iter == u_maxIter) {
		// Точка принадлежит множеству (внутри) -> черный цвет
		FragColor = vec4(0.0, 0.0, 0.0, 1.0);
	}
	else {
		// Точка снаружи -> градиент на основе количества итераций
		float t = float(iter) / float(u_maxIter);
		vec3 color = vec3(0.5 + 0.5 * cos(3.0 + t * 15.0 + vec3(0.0, 0.6, 1.0)));
		FragColor = vec4(color, 1.0);
	}
}
);

size_t _FcTest_Mandelbrot_GL_free(FcWindow_t* pWindow, void* pMandel) {
	_FcTest_Mandelbrot_t* mMandel = (_FcTest_Mandelbrot_t*)pMandel;
	if (mMandel == NULL) return 0;
	FcPlatform_GL_t* pPlatform_GL = &mMandel->mPlatform->mPlatform_GL;
	FcGL_Program_free(pPlatform_GL, &mMandel->mProgram);
	FcGL_Buffer_free_v1(pPlatform_GL, &mMandel->mBuffer);
	return 0;
}

size_t _FcTest_Mandelbrot_GL(FcWindow_t* pWindow, void* pMandel) {
	size_t mError;
	FcGL_Buffer_setting_v1_t mSetting;
	GLfloat mVertex[] = { -1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f };
	GLuint mIndex[] = { 0, 1, 3, 2 };
	_FcTest_Mandelbrot_t* mMandel = (_FcTest_Mandelbrot_t*)pMandel;
	mMandel->mIsMouseDown = false;

	FCLIBSSAFECALLF(mError, FcGL_Program(&mMandel->mPlatform->mPlatform_GL, pVertexMandelbrot, NULL, NULL, pFragmentMandelbrot, NULL, &mMandel->mProgram));
	mMandel->mWindow_WidthHeight[0] = FcWindow_getClientWidth(&mMandel->mUI.mWindow.mWindow);
	mMandel->mWindow_WidthHeight[1] = FcWindow_getClientHeight(&mMandel->mUI.mWindow.mWindow);

	mSetting.mVertexAttrib[0] = "positions";
	mSetting.mVertexOffset[0] = 0;
	mSetting.mVertexStride[0] = 0;
	mSetting.mVertexVectorLength[0] = 2;
	mSetting.mArrayData = mVertex;
	mSetting.mSizeArray = sizeof(mVertex);
	mSetting.mIndexData = mIndex;
	mSetting.mSizeIndex = sizeof(mIndex);
	FcGL_Buffer_v1(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram, &mMandel->mBuffer, &mSetting);

	mMandel->mProgram_ResolutionID = FcGL_Program_getUniformLocation(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram, "u_resolution");
	mMandel->mProgram_CenterID = FcGL_Program_getUniformLocation(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram, "u_center");
	mMandel->mProgram_Zoom_ID = FcGL_Program_getUniformLocation(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram, "u_zoom");
	mMandel->mProgram_maxIter_ID = FcGL_Program_getUniformLocation(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram, "u_maxIter");

	mMandel->mPrevX = 0;
	mMandel->mPrevY = 0;
	mMandel->mPinchDist = 0.0f;
	mMandel->mPinchFinger0X = 0;
	mMandel->mPinchFinger0Y = 0;
	mMandel->mPinchFinger1X = 0;
	mMandel->mPinchFinger1Y = 0;
	mMandel->mHasTwoFingers = false;
	mMandel->mQuit = false;
gError:
	return mError;
}

size_t _FcTest_Mandelbrot_GL_draw(FcWindow_t* pWindow, void* data) {
	_FcTest_Mandelbrot_t* mMandel = (_FcTest_Mandelbrot_t*)data;
	FcPlatform_GL_t* pPlatform_GL = &mMandel->mPlatform->mPlatform_GL;

	//glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	//glClearColor(1, 1, 1, 1);

	FcGL_Program_bind(&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram);

	FcGL_Program_Uniform_bind_f2(&mMandel->mPlatform->mPlatform_GL,
		&mMandel->mProgram, mMandel->mProgram_ResolutionID,
		mMandel->mWindow_WidthHeight[0],
		mMandel->mWindow_WidthHeight[1]);
	FcGL_Program_Uniform_bind_f2(
		&mMandel->mPlatform->mPlatform_GL, &mMandel->mProgram,
		mMandel->mProgram_CenterID, mMandel->mOffset[0], mMandel->mOffset[1]);
	FcGL_Program_Uniform_bind_f1(&mMandel->mPlatform->mPlatform_GL,
		&mMandel->mProgram, mMandel->mProgram_Zoom_ID,
		mMandel->mZoom);
	FcGL_Program_Uniform_bind_i1(&mMandel->mPlatform->mPlatform_GL,
		&mMandel->mProgram, mMandel->mProgram_maxIter_ID,
		256);

	FcGL_Buffer_bind_v1(pPlatform_GL, &mMandel->mBuffer);
	glDrawElements(GL_TRIANGLE_STRIP, 4, GL_UNSIGNED_INT, 0);
	
	return 0;
}

FcError_t Mandelbrot_QuitButton_Callback(size_t type, void* pUI, void* pData1, void* pData2) {
	_FcTest_Mandelbrot_t* mMandel = (_FcTest_Mandelbrot_t*)pData2;
	if (type == FCUI_OBJECT_BUTTON) {
		mMandel->mQuit = true;
	}
	return FCERROR_NOERROR;
}

size_t FcTest_MandelbrotInput(FcUI_Input_data_t* pInput, void* pMandel) {
	FcError_t mError = FCERROR_NOERROR;
	_FcTest_Mandelbrot_t* mMandel = (_FcTest_Mandelbrot_t*)pMandel;
	switch (pInput->mType) {
	case FCUI_INPUT_DEVICE_MOUSE:
		switch (pInput->mEvent.mMouse.mouseKeyCode) {
		case FCWINDOW_MOUSE_Left_PRESS:
			mMandel->mIsMouseDown = true;
			mMandel->mPrevX = pInput->mEvent.mMouse.x;
			mMandel->mPrevY = pInput->mEvent.mMouse.y;
			break;
		case FCWINDOW_MOUSE_Left_RELEASE:
			mMandel->mIsMouseDown = false;
			break;
		case FCWINDOW_MOUSE_Motion:
			if (mMandel->mIsMouseDown) {
				float dx = (float)(pInput->mEvent.mMouse.x - mMandel->mPrevX);
				float dy = (float)(pInput->mEvent.mMouse.y - mMandel->mPrevY);
				mMandel->mOffset[0] -= dx / mMandel->mWindow_WidthHeight[0] * (2.5f / mMandel->mZoom);
				mMandel->mOffset[1] += dy / mMandel->mWindow_WidthHeight[1] * (2.5f / mMandel->mZoom);
				mMandel->mPrevX = pInput->mEvent.mMouse.x;
				mMandel->mPrevY = pInput->mEvent.mMouse.y;
			}
			break;
		case FCWINDOW_MOUSE_ScrollUp:
			mMandel->mZoom *= 1.2f;
			mMandel->mIsMouseDown = false;
			break;
		case FCWINDOW_MOUSE_ScrollDown:
			mMandel->mZoom *= 0.8f;
			mMandel->mIsMouseDown = false;
			break;
		}
		break;
	case FCUI_INPUT_DEVICE_TOUCH:
		switch (pInput->mEvent.mTouch.touchKeyCode) {
		case FCWINDOW_TOUCH_TAP_PRESS:
			mMandel->mIsMouseDown = true;
			mMandel->mPrevX = (float)pInput->mEvent.mTouch.x;
			mMandel->mPrevY = (float)pInput->mEvent.mTouch.y;
			mMandel->mPinchDist = 0.0f;
			mMandel->mHasTwoFingers = false;
			break;
		case FCWINDOW_TOUCH_TAP_MOVE:
			if (mMandel->mHasTwoFingers) {
				// Two-finger pinch: update the closest finger and recalc distance
				float newX = (float)pInput->mEvent.mTouch.x;
				float newY = (float)pInput->mEvent.mTouch.y;
				float d0 = (newX - mMandel->mPinchFinger0X) * (newX - mMandel->mPinchFinger0X) +
					(newY - mMandel->mPinchFinger0Y) * (newY - mMandel->mPinchFinger0Y);
				float d1 = (newX - mMandel->mPinchFinger1X) * (newX - mMandel->mPinchFinger1X) +
					(newY - mMandel->mPinchFinger1Y) * (newY - mMandel->mPinchFinger1Y);

				if (d0 < d1) {
					mMandel->mPinchFinger0X = newX;
					mMandel->mPinchFinger0Y = newY;
				} else {
					mMandel->mPinchFinger1X = newX;
					mMandel->mPinchFinger1Y = newY;
				}

				float dx = mMandel->mPinchFinger1X - mMandel->mPinchFinger0X;
				float dy = mMandel->mPinchFinger1Y - mMandel->mPinchFinger0Y;
				float newDist = sqrtf(dx * dx + dy * dy);

				float delta = mMandel->mPinchDist - newDist;
				if (fabsf(delta) > 3.0f) {
					mMandel->mZoom += delta * 0.0001f;
					if (mMandel->mZoom < 0.5f) mMandel->mZoom = 0.5f;
					if (mMandel->mZoom > 10000.0f) mMandel->mZoom = 10000.0f;
					// Update zoom display
					//static _TCHAR zoomText[64];
					//snprintf(zoomText, 64, _T("Zoom: %.2f"), mMandel->mZoom);

					//FcUI_TextView_setText_GL0(&mMandel->mUI, 1, zoomText);
				}
				mMandel->mPinchDist = newDist;
			} else if (mMandel->mIsMouseDown) {
				float dx = (float)(pInput->mEvent.mTouch.x - mMandel->mPrevX);
				float dy = (float)(pInput->mEvent.mTouch.y - mMandel->mPrevY);
				mMandel->mOffset[0] -= dx / mMandel->mWindow_WidthHeight[0] * (2.5f / mMandel->mZoom);
				mMandel->mOffset[1] += dy / mMandel->mWindow_WidthHeight[1] * (2.5f / mMandel->mZoom);
				mMandel->mPrevX = (float)pInput->mEvent.mTouch.x;
				mMandel->mPrevY = (float)pInput->mEvent.mTouch.y;
			}
			break;
		case FCWINDOW_TOUCH_TAP_RELEASE:
			mMandel->mIsMouseDown = false;
			mMandel->mHasTwoFingers = false;
			mMandel->mPinchDist = 0.0f;
			break;
		case FCWINDOW_TOUCH_TAPS_PRESS:
			mMandel->mIsMouseDown = false;
			mMandel->mHasTwoFingers = true;
			mMandel->mPinchFinger0X = mMandel->mPrevX;
			mMandel->mPinchFinger0Y = mMandel->mPrevY;
			mMandel->mPinchFinger1X = (float)pInput->mEvent.mTouch.x;
			mMandel->mPinchFinger1Y = (float)pInput->mEvent.mTouch.y;
			{
				float dx = mMandel->mPinchFinger1X - mMandel->mPinchFinger0X;
				float dy = mMandel->mPinchFinger1Y - mMandel->mPinchFinger0Y;
				mMandel->mPinchDist = sqrtf(dx * dx + dy * dy);
			}
			break;
		case FCWINDOW_TOUCH_TAPS_ONE_RELEASE:
			mMandel->mHasTwoFingers = false;
			mMandel->mPinchDist = 0.0f;
			break;
		}
		break;
	case FCUI_INPUT_WINDOW_EVENT:
		if (pInput->mEvent.mEvent.uMsg == FCWINDOW_EVENT_CREATE) {

			FCLIBSSAFECALLF(mError, FcUI_GraphicsQueue_push_funcGL(&mMandel->mUI, _FcTest_Mandelbrot_GL, mMandel));
			FcUI_GraphicsQueue_sync(&mMandel->mUI);
			FCLIBSSAFECALLF(mError, FcUI_set_drawSceneGL(&mMandel->mUI, _FcTest_Mandelbrot_GL_draw, mMandel));

			break;
		}
		else if (pInput->mEvent.mEvent.uMsg == FCWINDOW_EVENT_DESTROY) {
			FCLIBSSAFECALLF(mError, FcUI_GraphicsQueue_push_funcGL(&mMandel->mUI, _FcTest_Mandelbrot_GL_free, mMandel));
			FcUI_GraphicsQueue_sync(&mMandel->mUI);
		}
		break;
	}

	if (mMandel->mQuit) {
		mError = 1;
		mMandel->mQuit = false;
		goto gError;
	}


gError:
	return mError;
}

FcError_t _FcTest_Mandelbrot(FcPlatform_t* pPlatform) {
	_FcTest_Mandelbrot_t	mMandel;
	FcUI_Setting_t			mConfig;
	FcUI_Font_Config_t		mFontConfig;
	FcUI_Object_Button_t	mButton;
	FcUI_Object_TextView_t mTextView;
	FcError_t mError  = FCERROR_NOERROR;
	memset(&mConfig, 0, sizeof(mConfig));
	memset(&mMandel, 0, sizeof(mMandel));
	memset(&mButton, 0, sizeof(mButton));
	memset(&mTextView, 0, sizeof(mTextView));
	mMandel.mPlatform = pPlatform;
	mMandel.mZoom = 2.5f;
	mMandel.mOffset[0] = -0.5f;
	mConfig.mWindowConfig.mY = 100;
	mConfig.mWindowConfig.mX = 100;
	mConfig.mWindowConfig.mWidth = 1280;
	mConfig.mWindowConfig.mHeight = 800;
	mConfig.mWindowConfig.mFullscreen = false;
	mConfig.mWindowConfig.mVSync = true;
	mConfig.mWindowConfig.mFunction = FcTest_MandelbrotInput;
	mConfig.mWindowConfig.mData = &mMandel;

	mConfig.mGraphicsConfig.mTypeConfig = FCUI_CONFIG_GRAPHICS_GL_0;
	mConfig.mGraphicsConfig.pResizeWindow = NULL;
	mConfig.mGraphicsConfig.mData = NULL;

	FCLIBSSAFECALLF(mError, FcUI_Object(&mConfig.mObjects));

	mFontConfig.mType = FCUI_FONT_ATLAS_SDF;
	mFontConfig.mData.mBasic.mPixelHeight = 63;
	memcpy(mFontConfig.mDictionary, _T(" ёйцукенгшщзхъфывапролджэячсмитьбю1234567890qwertyuiop[]asdfghjkl:'zxcvbnm,./QWERTYUIOP[]ASDFGHJKL;'ZXCVBNM,./"), sizeof(_T(" ёйцукенгшщзхъфывапролджэячсмитьбю1234567890qwertyuiop[]asdfghjkl:'zxcvbnm,./QWERTYUIOP[]ASDFGHJKL;'ZXCVBNM,./")));
	memcpy(mFontConfig.mFontName, _T("Times New Roman (TrueType)"), sizeof(_T("Times New Roman (TrueType)")));

	FcUI_Object_add_font(&mConfig.mObjects, &mFontConfig);

	mButton.mID = 0;
	mButton.mType = FCUI_OBJECT_BUTTON;
	mButton.mX = 1200;
	mButton.mY = 50;
	mButton.mWidth = 80;
	mButton.mHeight = 40;
	mButton.mFontHeight = 20;
	mButton.mDefaultColor = 0x3366ff33;
	mButton.mSelectColor = 0xff116699;
	mButton.mTextColor = 0xffffffff;
	mButton.mText[0] = _T('E');
	mButton.mText[1] = _T('x');
	mButton.mText[2] = _T('i');
	mButton.mText[3] = _T('t');
	mButton.mText[4] = 0;
	mButton.mCallback = Mandelbrot_QuitButton_Callback;
	mButton.mData = &mMandel;
	FCLIBSSAFECALLF(mError, FcUI_Object_add_button(&mConfig.mObjects, &mButton));

	mTextView.mID = 1;
	mTextView.mType = FCUI_OBJECT_TEXTVIEW;
	mTextView.mX = 150;
	mTextView.mY = 50;
	mTextView.mWidth = 200;
	mTextView.mHeight = 30;
	mTextView.mFontHeight = 20;
	mTextView.mDefaultColor = 0x88000000;
	mTextView.mSelectColor = 0x88000000;
	mTextView.mTextColor = 0xffffffff;
	memcpy(mTextView.mText, _T("Zoom: 2.50"), sizeof(_T("Zoom: 2.50")));
	FCLIBSSAFECALLF(mError, FcUI_Object_add_textView(&mConfig.mObjects, &mTextView));

	FCLIBSSAFECALLF(mError, FcUI(&mMandel.mUI, pPlatform, &mConfig));
	FCLIBSSAFECALLF(mError, FcUI_dispatch(&mMandel.mUI));


gError:
	FcUI_Object_free(&mConfig.mObjects);
	return mError;
}


#endif 